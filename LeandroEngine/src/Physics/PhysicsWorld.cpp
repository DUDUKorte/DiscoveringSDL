#include "PhysicsWorld.h"
#include "Core/Log.h"
#include "Renderer/Renderer3D.h"
#include "Scene/Scene.h"

#include <thread>
#include <algorithm>
#include <string_view>

// JOLT INCLUDES
#include <Jolt/Jolt.h>

#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>

#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>

#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/AllowedDOFs.h>

#include <Jolt/Geometry/AABox.h>

#ifdef JPH_DEBUG_RENDERER
#include <Jolt/Renderer/DebugRendererSimple.h>
#include <Jolt/Physics/Body/BodyManager.h>
#endif

namespace Layers {
	static constexpr JPH::ObjectLayer NON_MOVING = 0;
	static constexpr JPH::ObjectLayer MOVING = 1;
	static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
}

namespace BroadPhaseLayers {
	static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
	static constexpr JPH::BroadPhaseLayer MOVING(1);
	static constexpr JPH::uint NUM_LAYERS = 2;
}

class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
	BPLayerInterfaceImpl() {
		mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
		mObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
	}

	virtual JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }

	virtual JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override { return mObjectToBroadPhase[inLayer]; }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	virtual const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override {
		switch ((JPH::BroadPhaseLayer::Type)inLayer) {
			case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::NON_MOVING:	return "NON_MOVING"; break;
			case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::MOVING:		return "MOVING"; break;
			default: return "INVALID"; break;
		}
	}
#endif

private:
	JPH::BroadPhaseLayer mObjectToBroadPhase[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseLayerFilterImpl : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
	virtual bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
		switch (inLayer1){
			case Layers::NON_MOVING: return inLayer2 == BroadPhaseLayers::MOVING;
			case Layers::MOVING: return true;
			default: return false; break;
		}
	}
};

class ObjectLayerPairFilterImpl : public JPH::ObjectLayerPairFilter {
public:
	virtual bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override {
		switch (inObject1) {
			case Layers::NON_MOVING: return inObject2 == Layers::MOVING;
			case Layers::MOVING: return true;
			default: return false; break;
		}
	}
};

#ifdef JPH_DEBUG_RENDERER
class JoltDebugRenderer final : public JPH::DebugRendererSimple {
public:
	virtual void DrawLine(JPH::RVec3Arg inFrom, JPH::RVec3Arg inTo, JPH::ColorArg inColor) override
	{
		glm::vec3 from(
			static_cast<float>(inFrom.GetX()),
			static_cast<float>(inFrom.GetY()),
			static_cast<float>(inFrom.GetZ())
		);
		glm::vec3 to(
			static_cast<float>(inTo.GetX()),
			static_cast<float>(inTo.GetY()),
			static_cast<float>(inTo.GetZ())
		);
		JPH::Vec4 c = inColor.ToVec4();
		glm::vec4 color(c.GetX(), c.GetY(), c.GetZ(), c.GetW());
		LE::Renderer3D::UploadDebugLine(from, to, color);
	}

	virtual void DrawText3D(
		JPH::RVec3Arg inPosition,
		const std::string_view& inString,
		JPH::ColorArg inColor = JPH::Color::sWhite,
		float inHeight = 0.5f) override {}
};
#endif

namespace LE {
	
	struct Impl {
		std::unique_ptr<JPH::TempAllocatorImpl> TempAllocator;
		std::unique_ptr<JPH::JobSystemThreadPool> JobSystem;
		BPLayerInterfaceImpl BroadPhaseLayerInterface;
		ObjectVsBroadPhaseLayerFilterImpl ObjectVsBroadPhaseLayerFilter;
		ObjectLayerPairFilterImpl ObjectLayerPairFilter;
		JPH::PhysicsSystem PhysicsSystem;
		std::unordered_map<uint32_t, JPH::BodyID> EntityBodies;
		float Accumulator = 0.0f;

		// metodos internos
		JPH::ShapeRefC WrapWithOffset(JPH::ShapeRefC shape, const glm::vec3& offset, const glm::vec3& scale) {
			if (!shape || glm::length(offset) <= 0.0001f) { return shape; }
			glm::vec3 scaledOffset = offset * scale;
			return new JPH::RotatedTranslatedShape(JPH::Vec3(scaledOffset.x, scaledOffset.y, scaledOffset.z), JPH::Quat::sIdentity(), shape.GetPtr());
		}

		void DestroyBody(uint32_t entityID) {
			auto it = EntityBodies.find(entityID);
			if (it == EntityBodies.end()) { return; }

			JPH::BodyInterface& bodyInterface = PhysicsSystem.GetBodyInterface();
			if (bodyInterface.IsAdded(it->second)) {
				bodyInterface.RemoveBody(it->second);
				bodyInterface.DestroyBody(it->second);
				EntityBodies.erase(it);
			}
		}

		void CreateBody(uint32_t entityID, JPH::ShapeRefC shape, const glm::vec3& position, const glm::quat& rotation, const RigidBodyComponent& rigidbody, bool isTrigger) {
			if (!shape) { return; }
			DestroyBody(entityID);

			// converter o motion type
			JPH::EMotionType motionType = JPH::EMotionType::Static;
			JPH::ObjectLayer objectLayer = Layers::NON_MOVING;
			JPH::EActivation activation = JPH::EActivation::DontActivate;
			switch (rigidbody.Type) {
			case LE::MotionType::Static:
				motionType = JPH::EMotionType::Static;
				objectLayer = Layers::NON_MOVING;
				activation = JPH::EActivation::DontActivate;
				break;
			case LE::MotionType::Kinematic:
				motionType = JPH::EMotionType::Kinematic;
				objectLayer = Layers::MOVING;
				activation = JPH::EActivation::Activate;
				break;
			case LE::MotionType::Dynamic:
				motionType = JPH::EMotionType::Dynamic;
				objectLayer = Layers::MOVING;
				activation = JPH::EActivation::Activate;
				break;
			}

			// converter posição e rotação
			JPH::RVec3 joltPos(position.x, position.y, position.z);
			JPH::Quat joltRot(rotation.x, rotation.y, rotation.z, rotation.w);
			joltRot = joltRot.Normalized();

			// criar as settings
			JPH::BodyCreationSettings settings(shape.GetPtr(), joltPos, joltRot, motionType, objectLayer);
			settings.mFriction = rigidbody.Friction;
			settings.mRestitution = rigidbody.Restitution;
			settings.mGravityFactor = rigidbody.GravityFactor;
			settings.mIsSensor = isTrigger;

			if (rigidbody.Type == LE::MotionType::Dynamic) {
				settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
				settings.mMassPropertiesOverride.mMass = std::max(rigidbody.Mass, 0.001f);

				settings.mMotionQuality = JPH::EMotionQuality::LinearCast;

				JPH::EAllowedDOFs dofs = JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY | JPH::EAllowedDOFs::TranslationZ;
				if (!rigidbody.LockRotationX) {
					dofs = dofs | JPH::EAllowedDOFs::RotationX;
				}
				if (!rigidbody.LockRotationY) {
					dofs = dofs | JPH::EAllowedDOFs::RotationY;
				}
				if (!rigidbody.LockRotationZ) {
					dofs = dofs | JPH::EAllowedDOFs::RotationZ;
				}
				settings.mAllowedDOFs = dofs;
			}

			// finalmente criar o bglh
			JPH::BodyInterface& bodyInterface = PhysicsSystem.GetBodyInterface();
			JPH::BodyID bodyId = bodyInterface.CreateAndAddBody(settings, activation);
			EntityBodies.insert({ entityID, bodyId });

			if (!bodyId.IsInvalid()) {
				EntityBodies[entityID] = bodyId;
			}
		}

	};

#ifdef JPH_DEBUG_RENDERER
	static std::unique_ptr<JoltDebugRenderer> s_JoltDebugRenderer;

	static JoltDebugRenderer* GetJoltDebugRenderer()
	{
		if (!s_JoltDebugRenderer) {
			s_JoltDebugRenderer = std::make_unique<JoltDebugRenderer>();
		}
		return s_JoltDebugRenderer.get();
	}

	static JPH::Color ToJoltColor(bool isTrigger)
	{
		return isTrigger
			? JPH::Color(255, 215, 25, 255)   // Amarelo: Trigger
			: JPH::Color(40, 240, 90, 255);   // Verde: Collider sólido
	}
#endif

	PhysicsWorld::PhysicsWorld() = default;

	PhysicsWorld::~PhysicsWorld() = default;

	void PhysicsWorld::Init()
	{
		m_Impl = std::make_unique<Impl>();
																	// Memória scratch por frame
		m_Impl->TempAllocator = std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024);

		unsigned int numThreads = std::max(1u, std::thread::hardware_concurrency() - 1);
		m_Impl->JobSystem = std::make_unique<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, numThreads);

		m_Impl->PhysicsSystem.Init(4096, 0, 4096, 4096, m_Impl->BroadPhaseLayerInterface, m_Impl->ObjectVsBroadPhaseLayerFilter, m_Impl->ObjectLayerPairFilter);
		m_Impl->PhysicsSystem.SetGravity(JPH::Vec3(0.0f, -9.81f, 0.0f)); // Gravidade Global do mundo
	}

	void PhysicsWorld::Shutdown()
	{
		m_Impl.reset();
	}

	void PhysicsWorld::Step(float deltaTime)
	{
		if (!m_Impl) { return; }

		constexpr float fixedDt = 1.0f / 60.0f;
		float clampedDt = std::min(deltaTime, 0.1f);

		m_Impl->Accumulator += clampedDt;
		while (m_Impl->Accumulator >= fixedDt) {
			m_Impl->PhysicsSystem.Update(fixedDt, 1, m_Impl->TempAllocator.get(), m_Impl->JobSystem.get());
			m_Impl->Accumulator -= fixedDt;
		}
	}

	void PhysicsWorld::OptimizeBroadPhase()
	{
		m_Impl->PhysicsSystem.OptimizeBroadPhase();
	}

	void PhysicsWorld::ShutdownDebugRenderer()
	{
#ifdef JPH_DEBUG_RENDERER
		s_JoltDebugRenderer.reset();
#endif
	}

	void PhysicsWorld::DrawDebug()
	{
#ifdef JPH_DEBUG_RENDERER
		if (!m_Impl) { return; }

		JPH::BodyManager::DrawSettings settings;
		settings.mDrawShape = true;
		settings.mDrawShapeWireframe = true;
		settings.mDrawShapeColor = JPH::BodyManager::EShapeColor::MotionTypeColor;
		settings.mDrawVelocity = true;

		m_Impl->PhysicsSystem.DrawBodies(settings, GetJoltDebugRenderer());
#endif
	}

	void PhysicsWorld::CreateBoxBody(uint32_t entityID, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, const RigidBodyComponent& rigidBody, const BoxColliderComponent& collider, uint64_t userData /*= 0*/)
	{
		// criar p shape inicial
		glm::vec3 scaledHalf = collider.HalfExtends * glm::abs(scale);
		scaledHalf = glm::max(scaledHalf, glm::vec3(0.01f));

		float minAxis = std::min({ scaledHalf.x, scaledHalf.y, scaledHalf.z });
		float convexRadius = std::min(0.05f, minAxis * 0.5f);

		JPH::ShapeRefC shape = new JPH::BoxShape(JPH::Vec3(scaledHalf.x, scaledHalf.y, scaledHalf.z), convexRadius);
		shape = m_Impl->WrapWithOffset(shape, collider.Offset, scale);
		m_Impl->CreateBody(entityID, shape, position, rotation, rigidBody, collider.IsTrigger);
	}

	void PhysicsWorld::CreateSphereBody(uint32_t entityID, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, const RigidBodyComponent& rigidBody, const SphereColliderComponent& collider, uint64_t userData /*= 0*/)
	{
		// criar p shape inicial
		float maxScale = std::max({ glm::abs(scale.x), glm::abs(scale.y), glm::abs(scale.z), glm::abs(scale.z) });
		float radius = std::max(collider.Radius * maxScale, 0.01f);

		JPH::ShapeRefC shape = new JPH::SphereShape(radius);
		shape = m_Impl->WrapWithOffset(shape, collider.Offset, scale);
		m_Impl->CreateBody(entityID, shape, position, rotation, rigidBody, collider.IsTrigger);
	}

	void PhysicsWorld::CreateCapsuleBody(uint32_t entityID, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, const RigidBodyComponent& rigidBody, const CapsuleColliderComponent& collider, uint64_t userData /*= 0*/)
	{
		// criar p shape inicial
		float radiusScale = std::max(std::abs(scale.x), std::abs(scale.z));
		float radius = std::max(collider.Radius * radiusScale, 0.01f);
		float halfHeight = std::max(collider.HalfHeight * std::abs(scale.y), 0.01f);

		JPH::ShapeRefC shape = new JPH::CapsuleShape(halfHeight, radius);
		shape = m_Impl->WrapWithOffset(shape, collider.Offset, scale);
		m_Impl->CreateBody(entityID, shape, position, rotation, rigidBody, collider.IsTrigger);
	}

	void PhysicsWorld::CreateMeshBody(uint32_t entityID, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, const RigidBodyComponent& rigidBody, const MeshColliderComponent& collider, uint64_t userData /*= 0*/)
	{

	}

	void PhysicsWorld::DestroyBody(uint32_t entityID)
	{
		if (!m_Impl) { return; }
		m_Impl->DestroyBody(entityID);
	}

	bool PhysicsWorld::IsBodyActive(uint32_t entityID) const
	{
		if (!m_Impl) { return false; }
		auto it = m_Impl->EntityBodies.find(entityID);
		if (it == m_Impl->EntityBodies.end()) { return false; }

		JPH::BodyID bodyId = it->second;
		const JPH::BodyInterface& bodyInterface = m_Impl->PhysicsSystem.GetBodyInterface();
		if (!bodyInterface.IsAdded(it->second)) { return false; }


		return bodyInterface.IsActive(bodyId);
	}

	bool PhysicsWorld::HasBody(uint32_t entityID) const
	{
		if (!m_Impl) { return false; }
		auto it = m_Impl->EntityBodies.find(entityID);
		if (it == m_Impl->EntityBodies.end()) { return false; }

		JPH::BodyID bodyId = it->second;
		const JPH::BodyInterface& bodyInterface = m_Impl->PhysicsSystem.GetBodyInterface();
		return bodyInterface.IsAdded(bodyId);
	}

	void PhysicsWorld::GetBodyTransform(uint32_t entityID, glm::vec3& outPosition, glm::quat& outRotation) const
	{
		if (!m_Impl) { return; }
		auto it = m_Impl->EntityBodies.find(entityID);
		if (it == m_Impl->EntityBodies.end()) { return; }

		JPH::BodyID bodyId = it->second;
		const JPH::BodyInterface& bodyInterface = m_Impl->PhysicsSystem.GetBodyInterface();

		JPH::RVec3 joltPos;
		JPH::Quat joltRot;

		bodyInterface.GetPositionAndRotation(bodyId, joltPos, joltRot);
		outPosition = glm::vec3(static_cast<float>(joltPos.GetX()), static_cast<float>(joltPos.GetY()), static_cast<float>(joltPos.GetZ()));
		outRotation = glm::quat(joltRot.GetW(), joltRot.GetX(), joltRot.GetY(), joltRot.GetZ());
	}

	void PhysicsWorld::SetBodyTransform(uint32_t entityID, glm::vec3& inPosition, glm::quat& inRotation) const
	{
		if (!m_Impl) { return; }
		auto it = m_Impl->EntityBodies.find(entityID);
		if (it == m_Impl->EntityBodies.end()) { return; }

		JPH::BodyID bodyId = it->second;
		JPH::BodyInterface& bodyInterface = m_Impl->PhysicsSystem.GetBodyInterface();
		if (!bodyInterface.IsAdded(it->second)) { return; }

		JPH::RVec3 joltPos(inPosition.x, inPosition.y, inPosition.z);
		JPH::Quat joltRot = JPH::Quat(inRotation.x, inRotation.y, inRotation.z, inRotation.w).Normalized();
		
		bodyInterface.SetPositionAndRotationWhenChanged(bodyId, joltPos, joltRot, JPH::EActivation::DontActivate);
		//JPH::ShapeRefC shape = new JPH::RotatedTranslatedShape(joltPos, joltRot, bodyInterface.GetShape(bodyId).GetPtr());
		//bodyInterface.SetShape(bodyId, shape, false, JPH::EActivation::DontActivate);
	}

}


