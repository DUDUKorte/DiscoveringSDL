#pragma once
#include <string>
#include <entt/entt.hpp>
#include <memory>
#include <unordered_set>
#include "Physics/PhysicsWorld.h"

namespace LE {
	class Camera;

	class Entity;

	class Scene {
	public:
		Scene();
		~Scene() = default;
		void Clear();

		void MarkPhysicsDirty(entt::entity entity);
		void RebuildPhysicsWorld();

		Entity CreateEntity(const std::string& name = "Entity");
		void DestroyEntity(Entity entity);
		Entity CloneEntity(Entity entity);
		
		template <typename Component>
		void CopyEnttComponent(Entity srcEntity, Entity& dstEntity);

		void OnRuntimeStart();
		void OnRuntimeStop();

		void OnUpdateEditor(float deltaTime, LE::Camera* editorCamera);
		void OnUpdateRuntime(float deltaTime);

		void OnRender(LE::Camera* editorCamera);

		entt::registry& Reg() { return m_Registry; }
		static std::unique_ptr<Scene> Copy(Scene* other);
	
	private:
		void OnPhysicsComponentConstruct(entt::registry&, entt::entity entity);
		void OnPhysicsComponentDestroy(entt::registry&, entt::entity entity);
		void RebuildEntityPhysics(entt::entity entity);
		void FlushDirtyPhysicsEntities();

	private:
		entt::registry m_Registry;

		friend class Entity;
		friend class SceneSerializer;

		std::unique_ptr<PhysicsWorld> m_PhysicsWorld;
		std::unordered_set<entt::entity> m_DirtyPhysicsEntities;
	};
}