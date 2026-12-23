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
		uint32_t CreateBoxBody(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, const RigidBodyComponent& rigidBody, const BoxColliderComponent& collider, uint64_t userData = 0);
		void DestroyBody(uint32_t rawBodyID);
		bool IsBodyActive(uint32_t rawBodyID) const;
		void GetBodyTransform(uint32_t rawBodyID, glm::vec3& outPosition, glm::quat& outRotation) const;

		//debug
		static void InitDebugRenderer();
		static void ShutdownDebugRenderer();
		static void DrawBoxColliderDebug(
			const glm::vec3& position,
			const glm::quat& rotation,
			const glm::vec3& scale,
			const BoxColliderComponent& collider,
			const glm::vec4& color
		);

	private:
		std::unique_ptr<Impl> m_Impl;
	};

};
