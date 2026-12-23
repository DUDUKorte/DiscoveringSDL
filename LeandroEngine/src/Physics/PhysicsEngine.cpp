#include "PhysicsEngine.h"
#include "Renderer/Camera.h"
#include "Core/Log.h"

#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <utility>

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>

namespace LE {

	void PhysicsEngine::Init()
	{
		JPH::RegisterDefaultAllocator();
		JPH::Factory::sInstance = new JPH::Factory();
		JPH::RegisterTypes();
	}

	void PhysicsEngine::Shutdown()
	{
		PhysicsWorld::ShutdownDebugRenderer();
		JPH::UnregisterTypes();
		delete JPH::Factory::sInstance;
		JPH::Factory::sInstance = nullptr;
	}

	void PhysicsEngine::UpdateAndCheckCollision(Scene* scene)
	{
		if (!scene) return;

		auto& reg = scene->Reg();
		auto view = reg.view<TransformComponent, PhysicsComponent>();

		std::vector<entt::entity> colliders;
		for (auto [entityID, transComp, physComp] : view.each()) {
			physComp.BB.OutHits.clear();
			UpdateWorldBB(physComp, transComp);

			if (physComp.CollisionEnabled) {
				colliders.push_back(entityID);
			}
		}

		size_t count = colliders.size();
		for (size_t i = 0; i < count; i++) {
			entt::entity entA = colliders[i];
			auto& physA = reg.get<PhysicsComponent>(entA);

			for (size_t j = i + 1; j < count; j++) {
				entt::entity entB = colliders[j];
				auto& physB = reg.get<PhysicsComponent>(entB);

				CollisionHit hitResult;
				if (CheckBBCollision(physA.BB, physB.BB, hitResult)) {
					CollisionHit hitA;
					hitA.other = entB;
					hitA.penetration = hitResult.penetration;
					hitA.normal = hitResult.normal;
					hitA.channel = physB.Channel;
					physA.BB.OutHits.emplace_back(hitA);

					CollisionHit hitB;
					hitB.other = entA;
					hitB.penetration = hitResult.penetration;
					hitB.normal = -hitResult.normal;
					hitB.channel = physA.Channel;
					physB.BB.OutHits.emplace_back(hitB);
				}
			}
		}
	}

	void PhysicsEngine::ResolvePhysics(Scene* scene)
	{
		if (!scene) return;

		auto& reg = scene->Reg();
		auto view = reg.view<TransformComponent, PhysicsComponent>();

		for (auto [entityID, transComp, physComp] : view.each()) {
			if (!physComp.SimulatePhysics || !physComp.IsColliding()) continue;

			glm::vec3 totalPush(0.0f);

			for (const CollisionHit& hit : physComp.BB.OutHits) {
				bool otherSimulates = false;
				if (reg.valid(hit.other) && reg.all_of<PhysicsComponent>(hit.other)) {
					otherSimulates = reg.get<PhysicsComponent>(hit.other).SimulatePhysics;
				}

				if (otherSimulates) {
					totalPush += hit.normal * hit.penetration * 0.5f;
				}
				else {
					totalPush += hit.normal * hit.penetration;
				}

				float velAgainstOther = glm::dot(physComp.Velocity, hit.normal);
				if (velAgainstOther < 0.0f) {
					physComp.Velocity -= hit.normal * velAgainstOther;
				}
			}

			if (glm::length(totalPush) > 0.0f) {
				transComp.Position += totalPush;
				UpdateWorldBB(physComp, transComp);
			}
		}
	}

	void PhysicsEngine::UpdateWorldBB(PhysicsComponent& physComp, const TransformComponent& transComp)
	{
		BoundingBox& bb = physComp.BB;
		glm::mat4 mat = transComp.GetTransform();

		bb.localCenter = (bb.localMin + bb.localMax) * 0.5f + bb.offset;
		glm::vec3 localHalf = (bb.localMax - bb.localMin) * 0.5f * bb.sizeScale;

		bb.worldCenter = glm::vec3(mat * glm::vec4(bb.localCenter, 1.0f));

		bb.axes.x = glm::normalize(glm::vec3(mat[0]));
		bb.axes.y = glm::normalize(glm::vec3(mat[1]));
		bb.axes.z = glm::normalize(glm::vec3(mat[2]));

		glm::vec3 vx = glm::vec3(mat[0]) * localHalf.x;
		glm::vec3 vy = glm::vec3(mat[1]) * localHalf.y;
		glm::vec3 vz = glm::vec3(mat[2]) * localHalf.z;

		bb.halfExtends = glm::vec3(glm::length(vx), glm::length(vy), glm::length(vz));

		bb.obbPoints[0] = bb.worldCenter - vx - vy - vz;
		bb.obbPoints[1] = bb.worldCenter + vx - vy - vz;
		bb.obbPoints[2] = bb.worldCenter - vx + vy - vz;
		bb.obbPoints[3] = bb.worldCenter + vx + vy - vz;
		bb.obbPoints[4] = bb.worldCenter - vx - vy + vz;
		bb.obbPoints[5] = bb.worldCenter + vx - vy + vz;
		bb.obbPoints[6] = bb.worldCenter - vx + vy + vz;
		bb.obbPoints[7] = bb.worldCenter + vx + vy + vz;
	}

	bool PhysicsEngine::CheckBBCollision(const BoundingBox& a, const BoundingBox& b, CollisionHit& outHit)
	{
		outHit.penetration = FLT_MAX;
		bool found = false;

		glm::vec3 lList[15] = {
			a.axes.x, a.axes.y, a.axes.z,
			b.axes.x, b.axes.y, b.axes.z,
			glm::cross(a.axes.x, b.axes.x),
			glm::cross(a.axes.x, b.axes.y),
			glm::cross(a.axes.x, b.axes.z),
			glm::cross(a.axes.y, b.axes.x),
			glm::cross(a.axes.y, b.axes.y),
			glm::cross(a.axes.y, b.axes.z),
			glm::cross(a.axes.z, b.axes.x),
			glm::cross(a.axes.z, b.axes.y),
			glm::cross(a.axes.z, b.axes.z),
		};

		for (glm::vec3 l : lList) {
			if (glm::length(l) < 0.0001f) continue;
			l = glm::normalize(l);

			float distance = glm::abs(glm::dot(b.worldCenter - a.worldCenter, l));

			float raioA = (a.halfExtends.x * glm::abs(glm::dot(l, a.axes.x))) +
				(a.halfExtends.y * glm::abs(glm::dot(l, a.axes.y))) +
				(a.halfExtends.z * glm::abs(glm::dot(l, a.axes.z)));

			float raioB = (b.halfExtends.x * glm::abs(glm::dot(l, b.axes.x))) +
				(b.halfExtends.y * glm::abs(glm::dot(l, b.axes.y))) +
				(b.halfExtends.z * glm::abs(glm::dot(l, b.axes.z)));

			float overlap = (raioA + raioB) - distance;
			if (overlap < 0.0f) {
				return false;
			}

			if (overlap < outHit.penetration) {
				outHit.penetration = overlap;
				outHit.normal = l;
				found = true;
			}
		}

		if (!found) return false;

		// Garante que a normal sempre aponta de B -> A
		if (glm::dot(a.worldCenter - b.worldCenter, outHit.normal) < 0.0f) {
			outHit.normal = -outHit.normal;
		}

		return true;
	}

	RaycastHit PhysicsEngine::Raycast(
		Scene* scene,
		glm::vec3 origin,
		glm::vec3 direction,
		float maxDist,
		entt::entity ignoreEntity,
		bool drawDebug,
		bool ignoreCollisionEnabled,
		const LE::Camera* debugCamera,
		bool usePerspective)
	{
		RaycastHit raycastResult;
		raycastResult.distance = FLT_MAX;
		raycastResult.outHit = false;

		if (!scene) return raycastResult;

		direction = glm::normalize(direction);

		auto view = scene->Reg().view<PhysicsComponent>();
		for (auto [entityID, physComp] : view.each()) {
			if (entityID == ignoreEntity || (!physComp.CollisionEnabled && !ignoreCollisionEnabled)) {
				continue;
			}

			const BoundingBox& bb = physComp.BB;
			glm::vec3 axes[3] = { bb.axes.x, bb.axes.y, bb.axes.z };
			float halfExtends[3] = { bb.halfExtends.x, bb.halfExtends.y, bb.halfExtends.z };

			float tMin = 0.0f;
			float tMax = maxDist;
			glm::vec3 eI(0.0f);
			bool hitMiss = false;

			glm::vec3 deltaP = bb.worldCenter - origin;
			for (int i = 0; i < 3; i++) {
				float distToCenter = glm::dot(deltaP, axes[i]);
				float f = glm::dot(direction, axes[i]);

				if (glm::epsilonEqual(glm::abs(f), 0.0f, 0.00001f)) {
					if (glm::abs(distToCenter) > halfExtends[i]) { hitMiss = true; break; }
					continue;
				}

				float t1 = (distToCenter - halfExtends[i]) / f;
				float t2 = (distToCenter + halfExtends[i]) / f;
				glm::vec3 normal = f > 0.0f ? -axes[i] : axes[i];

				if (t1 > t2) {
					std::swap(t1, t2);
					normal = -normal;
				}

				if (t1 > tMin) {
					tMin = t1;
					eI = normal;
				}
				tMax = glm::min(tMax, t2);

				if (tMin > tMax || tMax < 0.0f) {
					hitMiss = true;
					break;
				}
			}

			if (hitMiss) continue;

			if (tMin < raycastResult.distance) {
				raycastResult.distance = tMin;
				raycastResult.impactPoint = origin + tMin * direction;
				raycastResult.normal = eI;
				raycastResult.other = entityID;
				raycastResult.outHit = true;
			}
		}

		if (drawDebug && debugCamera) {
			DrawRayDebug(origin, direction, maxDist, raycastResult, debugCamera, usePerspective);
		}

		return raycastResult;
	}

	void PhysicsEngine::DrawRayDebug(glm::vec3 origin, glm::vec3 direction, float maxDist, const RaycastHit& hit, const LE::Camera* camera, bool usePerspective)
	{
		if (!camera) return;

		ImDrawList* drawList = ImGui::GetForegroundDrawList();
		ImGuiViewport* mainViewport = ImGui::GetMainViewport();
		glm::mat4 viewProj = camera->GetViewProjectionMatrix();

		auto WorldToScreen = [&](const glm::vec3& worldPos, ImVec2& outScreen) -> bool {
			glm::vec4 clip = viewProj * glm::vec4(worldPos, 1.0f);
			if (usePerspective && (clip.w <= 1e-6f || clip.z < 0.0f)) return false;
			glm::vec3 ndc = glm::vec3(clip) / clip.w;
			outScreen.x = mainViewport->Pos.x + (ndc.x * 0.5f + 0.5f) * mainViewport->Size.x;
			outScreen.y = mainViewport->Pos.y + (1.0f - (ndc.y * 0.5f + 0.5f)) * mainViewport->Size.y;
			return true;
			};

		glm::vec3 renderStart = origin;
		ImVec2 startScreen;
		if (!WorldToScreen(renderStart, startScreen)) {
			renderStart = origin + direction * 5.0f;
			if (!WorldToScreen(renderStart, startScreen)) {
				startScreen = ImVec2(mainViewport->Pos.x + mainViewport->Size.x * 0.5f,
					mainViewport->Pos.y + mainViewport->Size.y * 0.5f);
			}
		}

		if (hit.outHit) {
			ImVec2 hitScreen;
			if (WorldToScreen(hit.impactPoint, hitScreen)) {
				drawList->AddLine(startScreen, hitScreen, IM_COL32(255, 50, 50, 255), 2.5f);
				drawList->AddCircleFilled(hitScreen, 5.0f, IM_COL32(255, 20, 20, 255));

				ImVec2 normalEndScreen;
				if (WorldToScreen(hit.impactPoint + hit.normal * 30.0f, normalEndScreen)) {
					drawList->AddLine(hitScreen, normalEndScreen, IM_COL32(255, 230, 0, 255), 3.0f);
					drawList->AddCircleFilled(normalEndScreen, 3.5f, IM_COL32(255, 180, 0, 255));
				}
			}
		}
		else {
			ImVec2 endScreen;
			glm::vec3 endPoint = origin + direction * maxDist;
			if (WorldToScreen(endPoint, endScreen)) {
				drawList->AddLine(startScreen, endScreen, IM_COL32(50, 255, 80, 200), 1.5f);
			}
		}
	}

	void PhysicsEngine::DrawDebugBoxes(Scene* scene, const Camera* camera, bool usePerspective)
	{
		if (!scene || !camera) return;

		ImDrawList* drawList = ImGui::GetBackgroundDrawList();
		ImGuiViewport* mainViewport = ImGui::GetMainViewport();
		glm::mat4 viewProj = camera->GetViewProjectionMatrix();

		auto view = scene->Reg().view<PhysicsComponent>();
		for (auto [entityID, physComp] : view.each()) {
			if (!physComp.CollisionEnabled || !physComp.BB.ShowDebug) continue;

			const BoundingBox& bb = physComp.BB;

			ImVec2 screenPts[8];
			bool validCorner[8];

			for (int i = 0; i < 8; i++) {
				glm::vec4 clip = viewProj * glm::vec4(bb.obbPoints[i], 1.0f);
				if (usePerspective && (clip.w <= 1e-6f || clip.z < 0.0f)) {
					validCorner[i] = false;
					continue;
				}
				validCorner[i] = true;
				glm::vec3 ndc = glm::vec3(clip) / clip.w;

				float sx = mainViewport->Pos.x + (ndc.x * 0.5f + 0.5f) * mainViewport->Size.x;
				float sy = mainViewport->Pos.y + (1.0f - (ndc.y * 0.5f + 0.5f)) * mainViewport->Size.y;
				screenPts[i] = ImVec2(sx, sy);
			}

			if (physComp.IsColliding()) {
				glm::vec4 startClip = viewProj * glm::vec4(bb.worldCenter, 1.0f);
				if (!usePerspective || (startClip.w > 1e-6f && startClip.z >= 0.0f)) {
					glm::vec3 startNdc = glm::vec3(startClip) / startClip.w;
					ImVec2 startScreen(
						mainViewport->Pos.x + (startNdc.x * 0.5f + 0.5f) * mainViewport->Size.x,
						mainViewport->Pos.y + (1.0f - (startNdc.y * 0.5f + 0.5f)) * mainViewport->Size.y
					);

					for (const CollisionHit& hit : bb.OutHits) {
						glm::vec3 endWorld = bb.worldCenter + (hit.normal * hit.penetration);
						glm::vec4 endClip = viewProj * glm::vec4(endWorld, 1.0f);
						if (usePerspective && (endClip.w <= 1e-6f || endClip.z < 0.0f)) continue;

						glm::vec3 endNdc = glm::vec3(endClip) / endClip.w;
						ImVec2 endScreen(
							mainViewport->Pos.x + (endNdc.x * 0.5f + 0.5f) * mainViewport->Size.x,
							mainViewport->Pos.y + (1.0f - (endNdc.y * 0.5f + 0.5f)) * mainViewport->Size.y
						);

						drawList->AddLine(startScreen, endScreen, IM_COL32(255, 230, 0, 255), 3.0f);
						drawList->AddCircleFilled(endScreen, 5.0f, IM_COL32(255, 120, 0, 255));
					}
				}
			}

			ImU32 boxColor = physComp.IsColliding()
				? IM_COL32(255, 45, 45, 255)
				: IM_COL32(45, 255, 85, 255);

			static constexpr int edges[12][2] = {
				{ 0,1 },{ 1,3 },{ 3,2 },{ 2,0 },
				{ 4,5 },{ 5,7 },{ 7,6 },{ 6,4 },
				{ 0,4 },{ 1,5 },{ 2,6 },{ 3,7 }
			};

			for (int e = 0; e < 12; e++) {
				int i0 = edges[e][0];
				int i1 = edges[e][1];
				if (validCorner[i0] && validCorner[i1]) {
					drawList->AddLine(screenPts[i0], screenPts[i1], boxColor, 2.0f);
				}
			}
		}
	}

}
