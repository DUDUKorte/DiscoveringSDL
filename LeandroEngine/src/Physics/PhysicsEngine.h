#pragma once
#include <Physics/BoundingBox.h>
#include <Scene/Scene.h>
#include <Scene/Components.h>

class Camera;

namespace LE {

	class PhysicsEngine {
	public:

		static void Init();
		static void Shutdown();


		static void UpdateAndCheckCollision(Scene* scene);
		static void ResolvePhysics(Scene* scene);

		static RaycastHit Raycast(
			Scene* scene,
			glm::vec3 origin,
			glm::vec3 direction,
			float maxDist,
			entt::entity ignoreEntity = entt::null,
			bool drawDebug = false,
			bool ignoreCollisionEnabled = false,
			const Camera* debugCamera = nullptr,
			bool usePerspective = false
		);

		static void UpdateWorldBB(PhysicsComponent& physComp, const TransformComponent& transComp);
		static bool CheckBBCollision(const BoundingBox& a, const BoundingBox& b, CollisionHit& outHit);

		static void DrawDebugBoxes(Scene* scene, const Camera* camera, bool usePerspective);
		static void DrawRayDebug(glm::vec3 origin, glm::vec3 direction, float maxDist, const RaycastHit& hit, const Camera* camera, bool usePerspective);
	};

}
