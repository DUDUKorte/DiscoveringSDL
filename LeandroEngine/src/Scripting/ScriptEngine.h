#pragma once

#include <sol/sol.hpp>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

union SDL_Event;

namespace LE {
	class Camera;

	class Scene;
	class Entity;

	class ScriptEngine {
	public:
		static void Init();
		static void Shutdown();

		// Contexto
		static void SetActiveScene(Scene* scene);
		static void SetActiveCamera(LE::Camera* camera);
		static void SetBGColorPtr(glm::vec3* bgColor);
		static void SetRestartGameCallback(std::function<void()> callback);
		static void SetPlaySoundCallback(std::function<void(const std::string&, float)> callback);

		// Ciclo de vida dos scripts
		static bool LoadEntityScript(Entity entity, const std::string& filepath);
		static void UnloadEntityScript(Entity entity);
		static void ClearEnvironments();

		static void OnBeginPlay(Entity entity);
		static void OnTick(Entity entity, uint64_t deltaTime);
		static void OnUI(Entity entity);
		static void OnInput(Entity entity, const SDL_Event* event);
		static void OnDestroy(Entity entity);

		// Destruição segura
		static void QueueDestroy(entt::entity entity);
		static void FlushPendingDestroys();

		static sol::state& GetLuaState() { return m_Lua; }

	private:
		static void InitLuaBindings();

		static sol::state m_Lua;
		static std::unordered_map<entt::entity, sol::environment> s_EntityEnvs;
		static std::vector<entt::entity> s_PendingDestroy;

		static Scene* s_ActiveScene;
		static LE::Camera* s_ActiveCamera;
		static glm::vec3* s_BGColor;
		static std::function<void()> s_OnRestartGame;
		static std::function<void(const std::string&, float)> s_OnPlaySound;
	};

}
