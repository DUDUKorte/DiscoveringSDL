#include "ScriptEngine.h"
#include "Scene/Scene.h"
#include "Scene/Entity.h"
#include "Scene/Components.h"
#include "Core/Application.h"
#include "Core/Log.h"
#include "Physics/PhysicsEngine.h"
#include "Renderer/Camera.h"
#include "Renderer/Renderer3D.h"
#include "Assets/AssetManager.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtc/random.hpp>
#include <algorithm>

sol::state LE::ScriptEngine::m_Lua;
std::unordered_map<entt::entity, sol::environment> LE::ScriptEngine::s_EntityEnvs;
std::vector<entt::entity> LE::ScriptEngine::s_PendingDestroy;

LE::Scene* LE::ScriptEngine::s_ActiveScene = nullptr;
Camera* LE::ScriptEngine::s_ActiveCamera = nullptr;
glm::vec3* LE::ScriptEngine::s_BGColor = nullptr;
std::function<void()> LE::ScriptEngine::s_OnRestartGame = nullptr;
std::function<void(const std::string&, float)> LE::ScriptEngine::s_OnPlaySound = nullptr;

void LE::ScriptEngine::Init() {
	InitLuaBindings();
}

void LE::ScriptEngine::Shutdown() {
	ClearEnvironments();
	s_ActiveScene = nullptr;
	s_ActiveCamera = nullptr;
	s_BGColor = nullptr;
	s_OnRestartGame = nullptr;
	s_OnPlaySound = nullptr;
}

void LE::ScriptEngine::SetActiveScene(Scene* scene) { s_ActiveScene = scene; }
void LE::ScriptEngine::SetActiveCamera(Camera* camera) { s_ActiveCamera = camera; }
void LE::ScriptEngine::SetBGColorPtr(glm::vec3* bgColor) { s_BGColor = bgColor; }
void LE::ScriptEngine::SetRestartGameCallback(std::function<void()> callback) { s_OnRestartGame = std::move(callback); }
void LE::ScriptEngine::SetPlaySoundCallback(std::function<void(const std::string&, float)> callback) { s_OnPlaySound = std::move(callback); }

bool LE::ScriptEngine::LoadEntityScript(Entity entity, const std::string& filepath) {
	if (!entity) return false;

	std::string relPath = LE::AssetManager::ToRelativeAssetPath(filepath);
	if (relPath.empty()) return false;

	// Cria um ambiente isolado para essa mesh que herda as funções globais (vec3, math, etc.)
	sol::environment env(m_Lua, sol::create, m_Lua.globals());

	// Atribui as variáveis primeiro pra n...
	if (!entity.HasComponent<ScriptComponent>()) {
		entity.AddComponent<ScriptComponent>();
	}
	auto& scriptComp = entity.GetComponent<ScriptComponent>();
	scriptComp.ScriptPath = relPath;
	s_EntityEnvs[(entt::entity)entity] = env;

	// Compila e carrega o arquivo .lua de forma segura // aka: n vai crashar
	auto result = m_Lua.safe_script_file(relPath, env, sol::script_pass_on_error);
	if (!result.valid()) {
		sol::error err = result;
		LE_CORE_ERROR(std::string("Erro ao compilar Lua (") + relPath + "): " + err.what());
		s_EntityEnvs.erase((entt::entity)entity);
		return false;
	}

	LE_CORE_INFO("Script Lua compilado com sucesso: " + relPath);
	return true;
}

void LE::ScriptEngine::UnloadEntityScript(Entity entity) {
	if (!entity) return;
	s_EntityEnvs.erase((entt::entity)entity);
}

void LE::ScriptEngine::ClearEnvironments() {
	s_EntityEnvs.clear();
	s_PendingDestroy.clear();
}

void LE::ScriptEngine::OnBeginPlay(Entity entity) {
	auto it = s_EntityEnvs.find((entt::entity)entity);
	if (it == s_EntityEnvs.end() || !it->second.valid()) return;

	sol::protected_function func = it->second["BeginPlay"];
	if (func.valid()) {
		auto res = func(entity);
		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no BeginPlay: ") + err.what());
		}
	}
}

void LE::ScriptEngine::OnTick(Entity entity, float deltaTime) {
	auto it = s_EntityEnvs.find((entt::entity)entity);
	if (it == s_EntityEnvs.end() || !it->second.valid()) return;

	sol::protected_function func = it->second["EventTick"];
	if (func.valid()) {
		auto res = func(entity, deltaTime);
		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no EventTick: ") + err.what());
		}
	}
}

void LE::ScriptEngine::OnUI(Entity entity) {
	auto it = s_EntityEnvs.find((entt::entity)entity);
	if (it == s_EntityEnvs.end() || !it->second.valid()) return;

	sol::protected_function func = it->second["EventUI"];
	if (func.valid()) {
		auto res = func(entity);
		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no EventUI: ") + err.what());
		}
	}
}

void LE::ScriptEngine::OnInput(Entity entity, const SDL_Event* event) {
	auto it = s_EntityEnvs.find((entt::entity)entity);
	if (it == s_EntityEnvs.end() || !it->second.valid()) return;

	auto& env = it->second;

	auto callWithEntity = [&](sol::protected_function& func, auto&&... args) {
		auto res = func(entity, std::forward<decltype(args)>(args)...);
		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no Input: ") + err.what());
		}
		};

	if (event->type == SDL_EVENT_KEY_DOWN) {
		sol::protected_function func = env["EventInput"];
		if (func.valid()) {
			const char* keyName = SDL_GetKeyName(event->key.key);
			callWithEntity(func, std::string(keyName), event->key.repeat);
		}
	}
	else if (event->type == SDL_EVENT_KEY_UP) {
		sol::protected_function func = env["EventKeyUp"];
		if (func.valid()) {
			const char* keyName = SDL_GetKeyName(event->key.key);
			callWithEntity(func, std::string(keyName));
		}
	}
	else if (event->type == SDL_EVENT_MOUSE_MOTION) {
		sol::protected_function func = env["EventMouseMotion"];
		if (func.valid()) {
			callWithEntity(func, event->motion.xrel, event->motion.yrel);
		}
	}
	else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP) {
		sol::protected_function func = env["EventMouseButton"];
		if (func.valid()) {
			bool isPressed = (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
			callWithEntity(func, static_cast<int>(event->button.button), isPressed);
		}
	}
	else if (event->type == SDL_EVENT_MOUSE_WHEEL) {
		sol::protected_function func = env["EventMouseWheel"];
		if (func.valid()) {
			callWithEntity(func, event->wheel.y);
		}
	}
}

void LE::ScriptEngine::OnDestroy(Entity entity) {
	auto it = s_EntityEnvs.find((entt::entity)entity);
	if (it == s_EntityEnvs.end() || !it->second.valid()) return;

	sol::protected_function func = it->second["OnDestroy"];
	if (func.valid()) {
		auto res = func(entity);
		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no OnDestroy: ") + err.what());
		}
	}
}

void LE::ScriptEngine::QueueDestroy(entt::entity entity) {
	if (entity == entt::null) return;
	if (std::find(s_PendingDestroy.begin(), s_PendingDestroy.end(), entity) == s_PendingDestroy.end()) {
		s_PendingDestroy.push_back(entity);
	}
}

void LE::ScriptEngine::FlushPendingDestroys() {
	if (!s_ActiveScene || s_PendingDestroy.empty()) return;

	// Copia antes de iterar caso OnDestroy dê QueueDestroy em outra entidade
	auto toDestroy = s_PendingDestroy;
	s_PendingDestroy.clear();

	for (entt::entity id : toDestroy) {
		if (!s_ActiveScene->Reg().valid(id)) continue;
		Entity entity(id, s_ActiveScene);
		OnDestroy(entity);
		s_EntityEnvs.erase(id);
		s_ActiveScene->DestroyEntity(entity);
	}
}

void LE::ScriptEngine::InitLuaBindings()
{
	LE_CORE_TRACE("Binding Lua Classes....");
	m_Lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table);

	// Bind do glm::vec2
	m_Lua.new_usertype<glm::vec2>("vec2",
		sol::constructors<glm::vec2(), glm::vec2(float), glm::vec2(float, float)>(),
		"x", &glm::vec2::x,
		"y", &glm::vec2::y,
		sol::meta_function::addition, [](const glm::vec2& a, const glm::vec2& b) { return a + b; },
		sol::meta_function::subtraction, [](const glm::vec2& a, const glm::vec2& b) { return a - b; },
		sol::meta_function::unary_minus, [](const glm::vec2& a) { return -a; },
		sol::meta_function::multiplication, sol::overload(
			[](const glm::vec2& a, float b) { return a * b; },
			[](float a, const glm::vec2& b) { return a * b; },
			[](const glm::vec2& a, const glm::vec2& b) { return a * b; }
		),
		sol::meta_function::division, [](const glm::vec2& a, float b) { return a / b; },
		"length", [](const glm::vec2& v) { return glm::length(v); },
		"normalize", [](const glm::vec2& v) {
			float len = glm::length(v);
			return len > 0.0001f ? (v / len) : glm::vec2(0.0f);
		},
		"dot", [](const glm::vec2& a, const glm::vec2& b) { return glm::dot(a, b); },
		"distance", [](const glm::vec2& a, const glm::vec2& b) { return glm::distance(a, b); }
	);

	// Bind do glm::vec3
	m_Lua.new_usertype<glm::vec3>("vec3",
		sol::constructors<glm::vec3(), glm::vec3(float), glm::vec3(float, float, float)>(),
		"x", &glm::vec3::x,
		"y", &glm::vec3::y,
		"z", &glm::vec3::z,
		sol::meta_function::addition, [](const glm::vec3& a, const glm::vec3& b) { return a + b; },
		sol::meta_function::subtraction, [](const glm::vec3& a, const glm::vec3& b) { return a - b; },
		sol::meta_function::unary_minus, [](const glm::vec3& a) { return -a; },
		sol::meta_function::multiplication, sol::overload(
			[](const glm::vec3& a, float b) { return a * b; },
			[](float a, const glm::vec3& b) { return a * b; },
			[](const glm::vec3& a, const glm::vec3& b) { return a * b; }
		),
		sol::meta_function::division, [](const glm::vec3& a, float b) { return a / b; },
		"length", [](const glm::vec3& v) { return glm::length(v); },
		"normalize", [](const glm::vec3& v) {
			float len = glm::length(v);
			return len > 0.0001f ? (v / len) : glm::vec3(0.0f);
		},
		"dot", [](const glm::vec3& a, const glm::vec3& b) { return glm::dot(a, b); },
		"cross", [](const glm::vec3& a, const glm::vec3& b) { return glm::cross(a, b); },
		"distance", [](const glm::vec3& a, const glm::vec3& b) { return glm::distance(a, b); }
	);

	// Funções auxiliares de GLM
	m_Lua.set_function("lerp_vec3", [](const glm::vec3& a, const glm::vec3& b, float t) {
		return glm::mix(a, b, t);
		});
	m_Lua.set_function("lerp", [](float a, float b, float t) {
		return a + (b - a) * t;
		});
	m_Lua.set_function("smoothstep", [](float edge0, float edge1, float x) {
		return glm::smoothstep(edge0, edge1, x);
		});
	m_Lua.set_function("clamp", [](float val, float minVal, float maxVal) {
		return glm::clamp(val, minVal, maxVal);
		});
	m_Lua.set_function("move_towards", [](float current, float target, float maxDelta) {
		if (glm::abs(target - current) <= maxDelta) return target;
		return current + glm::sign(target - current) * maxDelta;
		});
	m_Lua.set_function("deg_to_rad", [](float degrees) { return glm::radians(degrees); });
	m_Lua.set_function("rad_to_deg", [](float radians) { return glm::degrees(radians); });
	m_Lua.set_function("rotate_x", [](const glm::vec3& v, float degrees) {
		return glm::rotateX(v, glm::radians(degrees));
		});
	m_Lua.set_function("rotate_y", [](const glm::vec3& v, float degrees) {
		return glm::rotateY(v, glm::radians(degrees));
		});
	m_Lua.set_function("rotate_z", [](const glm::vec3& v, float degrees) {
		return glm::rotateZ(v, glm::radians(degrees));
		});
	m_Lua.set_function("rand_range", [](float minVal, float maxVal) {
		return glm::linearRand(minVal, maxVal);
		});
	m_Lua.set_function("rand_int", [](int minVal, int maxVal) {
		return static_cast<int>(glm::linearRand(static_cast<float>(minVal), static_cast<float>(maxVal) + 0.9999f));
		});

	// Enums de componentes
	m_Lua.new_enum("LightType",
		"Directional", LightType::Directional,
		"Point", LightType::Point
	);
	m_Lua.new_enum("CollisionChannel",
		"WorldStatic", CollisionChannel::WorldStatic,
		"PlayerMesh", CollisionChannel::PlayerMesh,
		"TriggerMesh", CollisionChannel::TriggerMesh
	);

	// Bind do Transform
	m_Lua.new_usertype<TransformComponent>("Transform",
		"Position", &TransformComponent::Position,
		"Rotation", &TransformComponent::Rotation,
		"Scale", &TransformComponent::Scale
	);

	// materiais da mesh
	m_Lua.new_usertype<MaterialComponent>("Material",
		"Ambient", &MaterialComponent::Ambient,
		"Diffuse", &MaterialComponent::Diffuse,
		"Specular", &MaterialComponent::Specular,
		"Shininess", &MaterialComponent::Shininess,
		"BaseColor", &MaterialComponent::BaseColor,
		"AffectedByLights", &MaterialComponent::AffectedByLights
	);

	// colisão e física
	m_Lua.new_usertype<CollisionHit>("CollisionHit",
		"other", sol::property([](const CollisionHit& hit, sol::this_state s) -> sol::object {
			if (!s_ActiveScene || hit.other == entt::null || !s_ActiveScene->Reg().valid(hit.other)) {
				return sol::make_object(s, sol::lua_nil);
			}
			return sol::make_object(s, Entity(hit.other, s_ActiveScene));
			}),
		"normal", &CollisionHit::normal,
		"penetration", &CollisionHit::penetration,
		"channel", &CollisionHit::channel
	);
	m_Lua.new_usertype<RaycastHit>("RaycastHit",
		"outHit", &RaycastHit::outHit,
		"distance", &RaycastHit::distance,
		"impactPoint", &RaycastHit::impactPoint,
		"normal", &RaycastHit::normal,
		"other", sol::property([](const RaycastHit& hit, sol::this_state s) -> sol::object {
			if (!s_ActiveScene || hit.other == entt::null || !s_ActiveScene->Reg().valid(hit.other)) {
				return sol::make_object(s, sol::lua_nil);
			}
			return sol::make_object(s, Entity(hit.other, s_ActiveScene));
			})
	);

	// BaseMesh  Mesh  MeshLight (unificado em Entity no ECS)
	m_Lua.new_usertype<Entity>("Entity",
		// atributos principais
		"IsValid", [](const Entity& e) {
			return (bool)e && s_ActiveScene && s_ActiveScene->Reg().valid((entt::entity)e);
		},
		"GetID", [](const Entity& e) { return static_cast<uint32_t>(e); },
		"GetName", [](Entity& e) -> std::string {
			return e.HasComponent<NameComponent>() ? e.GetComponent<NameComponent>().Name : "";
		},
		"SetName", [](Entity& e, const std::string& name) {
			if (e.HasComponent<NameComponent>()) e.GetComponent<NameComponent>().Name = name;
		},
		"Destroy", [](Entity& e) { QueueDestroy((entt::entity)e); },

		// Checagem e adição dinâmica de componentes
		"HasMesh", [](const Entity& e) { return e.HasComponent<MeshComponent>(); },
		"HasMaterial", [](const Entity& e) { return e.HasComponent<MaterialComponent>(); },
		"HasLight", [](const Entity& e) { return e.HasComponent<LightComponent>(); },
		"HasPhysics", [](const Entity& e) { return e.HasComponent<PhysicsComponent>(); },
		"HasScript", [](const Entity& e) { return e.HasComponent<ScriptComponent>(); },
		"AddMesh", [](Entity& e) { if (!e.HasComponent<MeshComponent>()) e.AddComponent<MeshComponent>(); },
		"AddMaterial", [](Entity& e) { if (!e.HasComponent<MaterialComponent>()) e.AddComponent<MaterialComponent>(); },
		"AddLight", [](Entity& e) { if (!e.HasComponent<LightComponent>()) e.AddComponent<LightComponent>(); },
		"AddPhysics", [](Entity& e) {
			if (!e.HasComponent<PhysicsComponent>()) {
				auto& phys = e.AddComponent<PhysicsComponent>();
				if (e.HasComponent<MeshComponent>() && e.GetComponent<MeshComponent>().RawMesh) {
					auto& raw = e.GetComponent<MeshComponent>().RawMesh;
					phys.BB.localMin = raw->LocalMin;
					phys.BB.localMax = raw->LocalMax;
				}
				if (e.HasComponent<TransformComponent>()) {
					PhysicsEngine::UpdateWorldBB(phys, e.GetComponent<TransformComponent>());
				}
			}
		},

		// Mesh e visibilidade
		"GetHiddenInGame", [](Entity& e) {
			return e.HasComponent<MeshComponent>() ? e.GetComponent<MeshComponent>().HiddenInGame : false;
		},
		"SetHiddenInGame", [](Entity& e, bool hidden) {
			if (e.HasComponent<MeshComponent>()) e.GetComponent<MeshComponent>().HiddenInGame = hidden;
		},
		"GetVisible", [](Entity& e) {
			return e.HasComponent<MeshComponent>() ? e.GetComponent<MeshComponent>().Visible : false;
		},
		"SetVisible", [](Entity& e, bool visible) {
			if (e.HasComponent<MeshComponent>()) e.GetComponent<MeshComponent>().Visible = visible;
		},
		"GetTickEnabled", [](Entity& e) {
			return e.HasComponent<ScriptComponent>() ? e.GetComponent<ScriptComponent>().TickEnabled : false;
		},
		"SetTickEnabled", [](Entity& e, bool enabled) {
			if (e.HasComponent<ScriptComponent>()) e.GetComponent<ScriptComponent>().TickEnabled = enabled;
		},
		"GetInputEnabled", [](Entity& e) {
			return e.HasComponent<ScriptComponent>() ? e.GetComponent<ScriptComponent>().InputEnabled : false;
		},
		"SetInputEnabled", [](Entity& e, bool enabled) {
			if (e.HasComponent<ScriptComponent>()) e.GetComponent<ScriptComponent>().InputEnabled = enabled;
		},

		// Transform
		"GetTransform", [](Entity& e) -> TransformComponent& {
			return e.GetComponent<TransformComponent>();
		},
		"GetPosition", [](Entity& e) { return e.GetComponent<TransformComponent>().Position; },
		"SetPosition", [](Entity& e, const glm::vec3& pos) { e.GetComponent<TransformComponent>().Position = pos; },
		"AddPosition", [](Entity& e, const glm::vec3& delta) { e.GetComponent<TransformComponent>().Position += delta; },
		"GetRotation", [](Entity& e) { return e.GetComponent<TransformComponent>().Rotation; },
		"SetRotation", [](Entity& e, const glm::vec3& rot) { e.GetComponent<TransformComponent>().Rotation = rot; },
		"AddRotation", [](Entity& e, const glm::vec3& delta) { e.GetComponent<TransformComponent>().Rotation += delta; },
		"GetScale", [](Entity& e) { return e.GetComponent<TransformComponent>().Scale; },
		"SetScale", [](Entity& e, const glm::vec3& scl) { e.GetComponent<TransformComponent>().Scale = scl; },
		"GetForward", [](Entity& e) {
			glm::mat4 m = e.GetComponent<TransformComponent>().GetTransform();
			return glm::normalize(glm::vec3(m[2]));
		},
		"GetRight", [](Entity& e) {
			glm::mat4 m = e.GetComponent<TransformComponent>().GetTransform();
			return glm::normalize(glm::vec3(m[0]));
		},
		"GetUp", [](Entity& e) {
			glm::mat4 m = e.GetComponent<TransformComponent>().GetTransform();
			return glm::normalize(glm::vec3(m[1]));
		},
		"GetWorldCenter", [](Entity& e) {
			if (e.HasComponent<PhysicsComponent>()) return e.GetComponent<PhysicsComponent>().BB.worldCenter;
			return e.GetComponent<TransformComponent>().Position;
		},

		// Física e Colisão
		"GetVelocity", [](Entity& e) {
			return e.HasComponent<PhysicsComponent>() ? e.GetComponent<PhysicsComponent>().Velocity : glm::vec3(0.0f);
		},
		"SetVelocity", [](Entity& e, const glm::vec3& vel) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().Velocity = vel;
		},
		"AddVelocity", [](Entity& e, const glm::vec3& delta) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().Velocity += delta;
		},
		"GetCollision", [](Entity& e) {
			return e.HasComponent<PhysicsComponent>() ? e.GetComponent<PhysicsComponent>().CollisionEnabled : false;
		},
		"SetCollision", [](Entity& e, bool col) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().CollisionEnabled = col;
		},
		"GetSimulatePhysics", [](Entity& e) {
			return e.HasComponent<PhysicsComponent>() ? e.GetComponent<PhysicsComponent>().SimulatePhysics : false;
		},
		"SetSimulatePhysics", [](Entity& e, bool sim) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().SimulatePhysics = sim;
		},
		"GetCollisionChannel", [](Entity& e) {
			return e.HasComponent<PhysicsComponent>() ? e.GetComponent<PhysicsComponent>().Channel : CollisionChannel::WorldStatic;
		},
		"SetCollisionChannel", [](Entity& e, CollisionChannel ch) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().Channel = ch;
		},
		"SetBoxOffset", [](Entity& e, const glm::vec3& offset) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().BB.offset = offset;
		},
		"SetBoxScale", [](Entity& e, const glm::vec3& scale) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().BB.sizeScale = scale;
		},
		"SetShowDebugBox", [](Entity& e, bool show) {
			if (e.HasComponent<PhysicsComponent>()) e.GetComponent<PhysicsComponent>().BB.ShowDebug = show;
		},
		"IsColliding", [](Entity& e) {
			return e.HasComponent<PhysicsComponent>() ? e.GetComponent<PhysicsComponent>().IsColliding() : false;
		},
		"GetHits", [](Entity& e) {
			if (e.HasComponent<PhysicsComponent>()) {
				return sol::as_table(e.GetComponent<PhysicsComponent>().BB.OutHits);
			}
			return sol::as_table(std::vector<CollisionHit>{});
		},

		// Material
		"GetColor", [](Entity& e) {
			return e.HasComponent<MaterialComponent>() ? e.GetComponent<MaterialComponent>().BaseColor : glm::vec3(1.0f);
		},
		"SetColor", [](Entity& e, const glm::vec3& c) {
			if (!e.HasComponent<MaterialComponent>()) e.AddComponent<MaterialComponent>();
			e.GetComponent<MaterialComponent>().BaseColor = c;
		},
		"GetMaterial", [](Entity& e) -> MaterialComponent& {
			if (!e.HasComponent<MaterialComponent>()) e.AddComponent<MaterialComponent>();
			return e.GetComponent<MaterialComponent>();
		},
		"GetAffectedByLights", [](Entity& e) {
			return e.HasComponent<MaterialComponent>() ? e.GetComponent<MaterialComponent>().AffectedByLights : true;
		},
		"SetAffectedByLights", [](Entity& e, bool affected) {
			if (!e.HasComponent<MaterialComponent>()) e.AddComponent<MaterialComponent>();
			e.GetComponent<MaterialComponent>().AffectedByLights = affected;
		},
		"GetObj", [](Entity& e) -> std::string {
			return e.HasComponent<MeshComponent>() ? e.GetComponent<MeshComponent>().ObjPath : "None";
		},
		"SetObj", [](Entity& e, const std::string& path) {
			if (!e.HasComponent<MeshComponent>()) e.AddComponent<MeshComponent>();
			auto& meshComp = e.GetComponent<MeshComponent>();
			std::string relPath = AssetManager::ToRelativeAssetPath(path);
			if (!relPath.empty()) {
				meshComp.ObjPath = relPath;
				meshComp.RawMesh = AssetManager::LoadMesh(relPath);
				if (meshComp.RawMesh && e.HasComponent<PhysicsComponent>()) {
					auto& phys = e.GetComponent<PhysicsComponent>();
					phys.BB.localMin = meshComp.RawMesh->LocalMin;
					phys.BB.localMax = meshComp.RawMesh->LocalMax;
				}
			}
		},

		// Luz (antiga MeshLight)
		"SetLightColor", [](Entity& e, const glm::vec3& c) {
			if (e.HasComponent<LightComponent>()) e.GetComponent<LightComponent>().Color = c;
		},
		"GetLightColor", [](Entity& e) {
			return e.HasComponent<LightComponent>() ? e.GetComponent<LightComponent>().Color : glm::vec3(0.0f);
		},
		"SetIntensity", [](Entity& e, float i) {
			if (e.HasComponent<LightComponent>()) e.GetComponent<LightComponent>().Intensity = i;
		},
		"GetIntensity", [](Entity& e) {
			return e.HasComponent<LightComponent>() ? e.GetComponent<LightComponent>().Intensity : 0.0f;
		},
		"SetMaxDistance", [](Entity& e, float dist) {
			if (e.HasComponent<LightComponent>()) e.GetComponent<LightComponent>().MaxDistance = dist;
		},
		"GetMaxDistance", [](Entity& e) {
			return e.HasComponent<LightComponent>() ? e.GetComponent<LightComponent>().MaxDistance : 0.0f;
		},
		"SetLightType", [](Entity& e, LightType type) {
			if (e.HasComponent<LightComponent>()) e.GetComponent<LightComponent>().Type = type;
		},
		"GetLightType", [](Entity& e) {
			return e.HasComponent<LightComponent>() ? e.GetComponent<LightComponent>().Type : LightType::Point;
		},

		// Script
		"GetScript", [](Entity& e, sol::this_state s) -> sol::object {
			auto it = s_EntityEnvs.find((entt::entity)e);
			if (it != s_EntityEnvs.end() && it->second.valid()) {
				return sol::make_object(s, it->second);
			}
			return sol::make_object(s, sol::lua_nil);
		},
		"GetScriptPath", [](Entity& e) -> std::string {
			return e.HasComponent<ScriptComponent>() ? e.GetComponent<ScriptComponent>().ScriptPath : "";
		}
	);

	// PHYSICS!!!
	sol::table physics = m_Lua.create_named_table("Physics");
	physics.set_function("Raycast", sol::overload(
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist) {
			return PhysicsEngine::Raycast(s_ActiveScene, origin, dir, maxDist, entt::null, false, false, s_ActiveCamera, Renderer3D::UsePerspective);
		},
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist, sol::optional<Entity> ignore) {
			entt::entity ignoreId = ignore.has_value() ? (entt::entity)(*ignore) : entt::null;
			return PhysicsEngine::Raycast(s_ActiveScene, origin, dir, maxDist, ignoreId, false, false, s_ActiveCamera, Renderer3D::UsePerspective);
		},
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist, sol::optional<Entity> ignore, bool debug) {
			entt::entity ignoreId = ignore.has_value() ? (entt::entity)(*ignore) : entt::null;
			return PhysicsEngine::Raycast(s_ActiveScene, origin, dir, maxDist, ignoreId, debug, false, s_ActiveCamera, Renderer3D::UsePerspective);
		},
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist, sol::optional<Entity> ignore, bool debug, bool ignoreCol) {
			entt::entity ignoreId = ignore.has_value() ? (entt::entity)(*ignore) : entt::null;
			return PhysicsEngine::Raycast(s_ActiveScene, origin, dir, maxDist, ignoreId, debug, ignoreCol, s_ActiveCamera, Renderer3D::UsePerspective);
		}
	));

	// camera, pos, rot e vetores de direção // TODO >> MODIFICAR ISSO QUANDO TERMINAR DE FAZER A CÂMERA
	sol::table camera = m_Lua.create_named_table("Camera");
	camera.set_function("GetPos", []() { return s_ActiveCamera ? s_ActiveCamera->GetPos() : glm::vec3(0.0f); });
	camera.set_function("SetPos", [](const glm::vec3& pos) { if (s_ActiveCamera) s_ActiveCamera->SetPos(pos); });
	camera.set_function("AddPos", [](const glm::vec3& delta) { if (s_ActiveCamera) s_ActiveCamera->SetPos(s_ActiveCamera->GetPos() + delta); });
	camera.set_function("GetPitch", []() { return s_ActiveCamera ? s_ActiveCamera->GetRot().x : 0.0f; });
	camera.set_function("GetYaw", []() { return s_ActiveCamera ? s_ActiveCamera->GetRot().y : 0.0f; });
	camera.set_function("GetRot", []() { return s_ActiveCamera ? s_ActiveCamera->GetRot() : glm::vec2(0.0f); });
	camera.set_function("SetRot", [](float pitch, float yaw) { if (s_ActiveCamera) s_ActiveCamera->SetRot({ pitch, yaw }); });
	camera.set_function("GetForward", []() {
		if (!s_ActiveCamera) return glm::vec3(0.0f, 0.0f, 1.0f);
		return s_ActiveCamera->Get_N();
		});
	camera.set_function("GetRight", []() {
		if (!s_ActiveCamera) return glm::vec3(1.0f, 0.0f, 0.0f);
		return s_ActiveCamera->Get_U();
		});
	camera.set_function("GetForwardFlat", []() {
		if (!s_ActiveCamera) return glm::vec3(0.0f, 0.0f, 1.0f);
		glm::vec3 f = s_ActiveCamera->Get_N();
		f.y = 0.0f;
		float len = glm::length(f);
		return len > 0.0001f ? (f / len) : glm::vec3(0.0f, 0.0f, 1.0f);
		});
	camera.set_function("GetOrthoSize", []() { return s_ActiveCamera ? s_ActiveCamera->GetOrthoSize() : 100.0f; });
	camera.set_function("SetOrthoSize", [](float size) { if (s_ActiveCamera) s_ActiveCamera->SetOrthoSize(size); });
	camera.set_function("IsPerspective", []() { return s_ActiveCamera ? s_ActiveCamera->IsPerspective() : false; });
	camera.set_function("SetPerspective", [](bool persp) {
		if (s_ActiveCamera) {
			Renderer3D::UsePerspective = persp;
			s_ActiveCamera->SetPerspective(persp);
		}
		});

	// SCENE (pegar uma mesh no mundo)
	sol::table scene = m_Lua.create_named_table("Scene");
	scene.set_function("FindByName", [](const std::string& name, sol::this_state s) -> sol::object {
		if (!s_ActiveScene) return sol::make_object(s, sol::lua_nil);
		auto view = s_ActiveScene->Reg().view<NameComponent>();
		for (auto [id, nameComp] : view.each()) {
			if (nameComp.Name == name) {
				return sol::make_object(s, Entity(id, s_ActiveScene));
			}
		}
		return sol::make_object(s, sol::lua_nil);
		});
	scene.set_function("FindAllByName", [](const std::string& name) {
		std::vector<Entity> found;
		if (!s_ActiveScene) return sol::as_table(found);
		auto view = s_ActiveScene->Reg().view<NameComponent>();
		for (auto [id, nameComp] : view.each()) {
			if (nameComp.Name == name) {
				found.emplace_back(id, s_ActiveScene);
			}
		}
		return sol::as_table(found);
		});
	scene.set_function("GetAll", []() {
		std::vector<Entity> all;
		if (!s_ActiveScene) return sol::as_table(all);
		auto view = s_ActiveScene->Reg().view<NameComponent>();
		for (auto id : view) {
			all.emplace_back(id, s_ActiveScene);
		}
		return sol::as_table(all);
		});
	scene.set_function("CreateEntity", [](const std::string& name) -> Entity {
		if (!s_ActiveScene) return Entity();
		return s_ActiveScene->CreateEntity(name);
		});
	scene.set_function("DestroyEntity", [](Entity& e) {
		QueueDestroy((entt::entity)e);
		});
	scene.set_function("RestartGame", []() {
		if (s_OnRestartGame) s_OnRestartGame();
		});

	// pra spawnar novas instancias
	auto spawnMeshImpl = [](const std::string& name, const std::string& objPath, const glm::vec3& pos, const std::string& scriptPath) -> Entity {
		if (!s_ActiveScene) return Entity();

		Entity newEntity = s_ActiveScene->CreateEntity(name);
		newEntity.GetComponent<TransformComponent>().Position = pos;
		newEntity.AddComponent<MaterialComponent>();
		auto& meshComp = newEntity.AddComponent<MeshComponent>();

		// Carrega o OBJ, envia pra GPU e registra na cena ativa
		if (!objPath.empty() && objPath != "None") {
			std::string relObj = AssetManager::ToRelativeAssetPath(objPath);
			if (!relObj.empty()) {
				meshComp.ObjPath = relObj;
				meshComp.RawMesh = AssetManager::LoadMesh(relObj);
			}
		}

		auto& physComp = newEntity.AddComponent<PhysicsComponent>();
		if (meshComp.RawMesh) {
			physComp.BB.localMin = meshComp.RawMesh->LocalMin;
			physComp.BB.localMax = meshComp.RawMesh->LocalMax;
		}
		PhysicsEngine::UpdateWorldBB(physComp, newEntity.GetComponent<TransformComponent>());

		if (!scriptPath.empty()) {
			if (ScriptEngine::LoadEntityScript(newEntity, scriptPath)) {
				auto& scriptComp = newEntity.GetComponent<ScriptComponent>();
				scriptComp.TickEnabled = true;
				scriptComp.InputEnabled = true;
				ScriptEngine::OnBeginPlay(newEntity);
			}
		}

		return newEntity;
		};

	scene.set_function("SpawnMesh", sol::overload(
		[spawnMeshImpl](const std::string& name, const std::string& objPath, const glm::vec3& pos) {
			return spawnMeshImpl(name, objPath, pos, "");
		},
		[spawnMeshImpl](const std::string& name, const std::string& objPath, const glm::vec3& pos, const std::string& scriptPath) {
			return spawnMeshImpl(name, objPath, pos, scriptPath);
		}
	));

	scene.set_function("SpawnLight", sol::overload(
		[](const std::string& name, const glm::vec3& pos, const glm::vec3& color, float intensity) -> Entity {
			if (!s_ActiveScene) return Entity();
			Entity e = s_ActiveScene->CreateEntity(name);
			e.GetComponent<TransformComponent>().Position = pos;
			auto& light = e.AddComponent<LightComponent>();
			light.Type = LightType::Point;
			light.Color = color;
			light.Intensity = intensity;
			return e;
		},
		[](const std::string& name, const glm::vec3& pos, const glm::vec3& color, float intensity, LightType type) -> Entity {
			if (!s_ActiveScene) return Entity();
			Entity e = s_ActiveScene->CreateEntity(name);
			e.GetComponent<TransformComponent>().Position = pos;
			auto& light = e.AddComponent<LightComponent>();
			light.Type = type;
			light.Color = color;
			light.Intensity = intensity;
			return e;
		}
	));

	// UI (chamar dentro de EventUI(self) para rodar na fase de ImGui!)
	scene.set_function("UIBegin", [](const std::string& name) { return ImGui::Begin(name.c_str()); });
	scene.set_function("UIText", [](const std::string& text) { ImGui::TextUnformatted(text.c_str()); });
	scene.set_function("UIButton", [](const std::string& text) { return ImGui::Button(text.c_str()); });
	scene.set_function("UISameLine", []() { ImGui::SameLine(); });
	scene.set_function("UISeparator", []() { ImGui::Separator(); });
	scene.set_function("UICheckbox", [](const std::string& label, bool val) {
		bool changed = ImGui::Checkbox(label.c_str(), &val);
		return std::make_tuple(val, changed);
		});
	scene.set_function("UISliderFloat", [](const std::string& label, float val, float minVal, float maxVal) {
		bool changed = ImGui::SliderFloat(label.c_str(), &val, minVal, maxVal);
		return std::make_tuple(val, changed);
		});
	scene.set_function("UIEnd", []() { ImGui::End(); });

	// do Editor
	m_Lua.set_function("SetBGColor", [](const glm::vec3& c) { if (s_BGColor) *s_BGColor = c; });
	m_Lua.set_function("GetBGColor", []() { return s_BGColor ? *s_BGColor : glm::vec3(0.2f); });
	m_Lua.set_function("SetAmbientLight", [](const glm::vec3& c) { Renderer3D::AmbientLight = c; });
	m_Lua.set_function("GetAmbientLight", []() { return Renderer3D::AmbientLight; });
	m_Lua.set_function("SetHideCursor", [](bool hide) {
		LeandroApplication::Get().GetWindow().SetRelativeMouseMode(hide);
		});
	m_Lua.set_function("GetWindowWidth", []() { return LeandroApplication::Get().GetWindow().GetWidth(); });
	m_Lua.set_function("GetWindowHeight", []() { return LeandroApplication::Get().GetWindow().GetHeight(); });
	m_Lua.set_function("GetTime", []() { return static_cast<float>(SDL_GetTicks()) / 1000.0f; });

	m_Lua.set_function("IsKeyPressed", [](int scancode) -> bool {
		int numkeys = 0;
		const bool* keystate = SDL_GetKeyboardState(&numkeys);
		return (scancode >= 0 && scancode < numkeys) ? keystate[scancode] : false;
		});
	m_Lua.set_function("GetKeyAxis", [](int positiveScancode, int negativeScancode) -> float {
		int numkeys = 0;
		const bool* keystate = SDL_GetKeyboardState(&numkeys);
		float pos = (positiveScancode >= 0 && positiveScancode < numkeys && keystate[positiveScancode]) ? 1.0f : 0.0f;
		float neg = (negativeScancode >= 0 && negativeScancode < numkeys && keystate[negativeScancode]) ? 1.0f : 0.0f;
		return pos - neg;
		});
	m_Lua.set_function("IsMousePressed", [](int button) -> bool {
		SDL_MouseButtonFlags state = SDL_GetMouseState(nullptr, nullptr);
		return (state & (1u << (button - 1))) != 0;
		});
	m_Lua.set_function("GetMousePos", []() {
		float x = 0.0f, y = 0.0f;
		SDL_GetMouseState(&x, &y);
		return glm::vec2(x, y);
		});
	m_Lua.set_function("PlaySound", sol::overload(
		[](const std::string& path) {
			if (s_OnPlaySound) s_OnPlaySound(path, 1.0f);
			else LE_CORE_WARN("PlaySound chamado, mas AudioEngine/callback ainda nao configurado: " + path);
		},
		[](const std::string& path, float gain) {
			if (s_OnPlaySound) s_OnPlaySound(path, gain);
			else LE_CORE_WARN("PlaySound chamado, mas AudioEngine/callback ainda nao configurado: " + path);
		}
	));

	// INPUTS
	m_Lua.new_enum("Key",
		"W", SDL_SCANCODE_W,
		"A", SDL_SCANCODE_A,
		"S", SDL_SCANCODE_S,
		"D", SDL_SCANCODE_D,
		"Q", SDL_SCANCODE_Q,
		"E", SDL_SCANCODE_E,
		"R", SDL_SCANCODE_R,
		"F", SDL_SCANCODE_F,
		"C", SDL_SCANCODE_C,
		"X", SDL_SCANCODE_X,
		"Z", SDL_SCANCODE_Z,
		"Num0", SDL_SCANCODE_0,
		"Num1", SDL_SCANCODE_1,
		"Num2", SDL_SCANCODE_2,
		"Num3", SDL_SCANCODE_3,
		"Num4", SDL_SCANCODE_4,
		"Num5", SDL_SCANCODE_5,
		"Num6", SDL_SCANCODE_6,
		"Num7", SDL_SCANCODE_7,
		"Num8", SDL_SCANCODE_8,
		"Num9", SDL_SCANCODE_9,
		"Space", SDL_SCANCODE_SPACE,
		"Enter", SDL_SCANCODE_RETURN,
		"Backspace", SDL_SCANCODE_BACKSPACE,
		"Shift", SDL_SCANCODE_LSHIFT,
		"Ctrl", SDL_SCANCODE_LCTRL,
		"Alt", SDL_SCANCODE_LALT,
		"Tab", SDL_SCANCODE_TAB,
		"Escape", SDL_SCANCODE_ESCAPE,
		"Up", SDL_SCANCODE_UP,
		"Down", SDL_SCANCODE_DOWN,
		"Left", SDL_SCANCODE_LEFT,
		"Right", SDL_SCANCODE_RIGHT,
		"F1", SDL_SCANCODE_F1,
		"F2", SDL_SCANCODE_F2,
		"F3", SDL_SCANCODE_F3,
		"F4", SDL_SCANCODE_F4,
		"F5", SDL_SCANCODE_F5,
		"F6", SDL_SCANCODE_F6,
		"F7", SDL_SCANCODE_F7,
		"F8", SDL_SCANCODE_F8
	);
	m_Lua.new_enum("Mouse",
		"Left", SDL_BUTTON_LEFT,
		"Middle", SDL_BUTTON_MIDDLE,
		"Right", SDL_BUTTON_RIGHT
	);

	// LOGS
	sol::table log = m_Lua.create_named_table("Log");
	log.set_function("Trace", [](const std::string& msg) { LE_TRACE("[LUA] " + msg); });
	log.set_function("Info", [](const std::string& msg) { LE_INFO("[LUA] " + msg); });
	log.set_function("Warn", [](const std::string& msg) { LE_WARN("[LUA] " + msg); });
	log.set_function("Error", [](const std::string& msg) { LE_ERROR("[LUA] " + msg); });

	LE_CORE_INFO("Script Engine Setup Complete!");
}
