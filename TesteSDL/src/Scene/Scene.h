#pragma once
#include <string>
#include <entt/entt.hpp>
#include <memory>

class Camera;

namespace LE {

	class Entity;

	class Scene {
	public:
		Scene() = default;
		Scene(Scene& sceneCopy) {
			m_Registry.swap(sceneCopy.Reg());
		};
		~Scene() = default;

		Entity CreateEntity(const std::string& name = "Entity");
		void DestroyEntity(Entity entity);

		void OnUpdateEditor(float ts, Camera* editorCamera);
		void OnUpdateRuntime(float ts);

		entt::registry& Reg() { return m_Registry; }
		static std::unique_ptr<Scene> Copy(Scene* other);

	private:
		entt::registry m_Registry;

		friend class Entity;
		friend class SceneSerializer;
	};

}