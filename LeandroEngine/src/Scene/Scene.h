#pragma once
#include <string>
#include <entt/entt.hpp>
#include <memory>


namespace LE {
	class Camera;

	class Entity;

	class Scene {
	public:
		Scene() = default;
		~Scene() = default;
		void Clear();

		Entity CreateEntity(const std::string& name = "Entity");
		void DestroyEntity(Entity entity);
		Entity CloneEntity(Entity entity);
		
		template <typename Component>
		void CopyEnttComponent(Entity srcEntity, Entity& dstEntity);

		void OnUpdateEditor(float ts, LE::Camera* editorCamera);
		void OnUpdateRuntime(float ts);

		entt::registry& Reg() { return m_Registry; }
		static std::unique_ptr<Scene> Copy(Scene* other);

	private:
		entt::registry m_Registry;

		friend class Entity;
		friend class SceneSerializer;
	};
}