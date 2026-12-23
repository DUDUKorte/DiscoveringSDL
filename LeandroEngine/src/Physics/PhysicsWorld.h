#pragma once

#include <memory>
#include <cstdint>
#include <Core/LeandroMath.h>
#include "Scene/Components.h"


namespace LE {
	struct Impl;

	class PhysicsWorld {
	public:
		PhysicsWorld();
		~PhysicsWorld();

		void Init();
		void Shutdown();

		void Step(float deltaTime);
		void OptimizeBroadPhase();
		void DrawDebug();
		void DestroyBody(uint32_t entityID);
		bool IsBodyActive(uint32_t entityID) const;
		bool HasBody(uint32_t entityID) const;
		void GetBodyTransform(uint32_t entityID, glm::vec3& outPosition, glm::quat& outRotation) const;
		void SetBodyTransform(uint32_t entityID, glm::vec3& inPosition, glm::quat& inRotation) const;
		uint32_t CreateBoxBody(uint32_t entityID, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, const RigidBodyComponent& rigidBody, const BoxColliderComponent& collider, uint64_t userData = 0);

		//debug
		static void ShutdownDebugRenderer();

	private:
		std::unique_ptr<Impl> m_Impl;
	};

};
