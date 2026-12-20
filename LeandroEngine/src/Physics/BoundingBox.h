#pragma once
#include <vector>
#include <Core/LeandroMath.h>
#include <entt/entt.hpp> // ajuste se o seu include for <entt.hpp>

namespace LE {

	enum class CollisionChannel {
		WorldStatic = 0,
		PlayerMesh = 1,
		TriggerMesh = 2
	};

	struct RaycastHit {
		bool outHit = false;
		float distance = 0.0f;
		glm::vec3 impactPoint = { 0.0f, 0.0f, 0.0f };
		glm::vec3 normal = { 0.0f, 0.0f, 0.0f };
		entt::entity other = entt::null;
	};

	struct CollisionHit {
		entt::entity other = entt::null;
		glm::vec3 normal = { 0.0f, 0.0f, 0.0f };
		float penetration = 0.0f;
		CollisionChannel channel = CollisionChannel::WorldStatic;
	};

	struct BoundingBox {
		glm::vec3 localMin = { -0.5f, -0.5f, -0.5f };
		glm::vec3 localMax = { 0.5f, 0.5f, 0.5f };

		glm::vec3 worldMin = { 0.0f, 0.0f, 0.0f };
		glm::vec3 worldMax = { 0.0f, 0.0f, 0.0f };

		glm::vec3 offset = { 0.0f, 0.0f, 0.0f };
		glm::vec3 sizeScale = { 1.0f, 1.0f, 1.0f };

		glm::vec3 localCenter = { 0.0f, 0.0f, 0.0f };
		glm::vec3 worldCenter = { 0.0f, 0.0f, 0.0f };

		Axis axes;
		glm::vec3 obbPoints[8] = {};
		glm::vec3 halfExtends = { 0.0f, 0.0f, 0.0f };

		bool ShowDebug = false;
		std::vector<CollisionHit> OutHits;
	};

}
