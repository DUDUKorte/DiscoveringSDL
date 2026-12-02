#include "ScriptEngine.h"
#include "BaseMesh.h"
#include "Mesh.h"
#include "MeshLight.h"
#include "EditorApp.h"
#include <Utils/Log.h>
#include "Physics/PhysicsEngine.h"
#include <glm/gtx/rotate_vector.hpp>

sol::state ScriptEngine::m_Lua;

void ScriptEngine::Init() {
	InitLuaBindings();
}

void ScriptEngine::Shutdown() {
	// Limpa estados se necessário
}

bool ScriptEngine::LoadMeshScript(BaseMesh* mesh, const std::string& filepath) {
	if (filepath.empty()) return false;


	// Cria um ambiente isolado para essa mesh que herda as funções globais (vec3, math, etc.)
	sol::environment env(m_Lua, sol::create, m_Lua.globals());
	
	// Atribui as variáveis primeiro pra n...
	mesh->GetLuaEnv() = env;
	mesh->GetScriptPath() = filepath;

	// Compila e carrega o arquivo .lua de forma segura // aka: n vai crashar
	auto result = m_Lua.safe_script_file(filepath, env, sol::script_pass_on_error);
	if (!result.valid()) {
		sol::error err = result;
		LE_CORE_ERROR(std::string("Erro ao compilar Lua (") + filepath + "): " + err.what());
		return false;
	}

	LE_CORE_INFO("Script Lua compilado com sucesso: " + filepath);
	return true;
}

void ScriptEngine::OnBeginPlay(BaseMesh* mesh) {
	if (!mesh->GetLuaEnv().valid()) return;

	sol::protected_function func = mesh->GetLuaEnv()["BeginPlay"];
	if (func.valid()) {
		sol::protected_function_result res;
		if (mesh->GetType() == MeshTypes::TypeLight)
			res = func(static_cast<MeshLight*>(mesh));
		else if (mesh->GetType() == MeshTypes::Type3D)
			res = func(static_cast<Mesh*>(mesh));
		else
			res = func(mesh);

		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no BeginPlay: ") + err.what());
		}
	}
}

void ScriptEngine::OnTick(BaseMesh* mesh, float deltaTime) {
	if (!mesh->GetLuaEnv().valid()) return;

	sol::protected_function func = mesh->GetLuaEnv()["EventTick"];
	if (func.valid()) {
		sol::protected_function_result res;
		if (mesh->GetType() == MeshTypes::TypeLight)
			res = func(static_cast<MeshLight*>(mesh), deltaTime);
		else if (mesh->GetType() == MeshTypes::Type3D)
			res = func(static_cast<Mesh*>(mesh), deltaTime);
		else
			res = func(mesh, deltaTime);

		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no EventTick: ") + err.what());
		}
	}
}

void ScriptEngine::OnInput(BaseMesh* mesh, const SDL_Event* event) {
	if (!mesh->GetLuaEnv().valid()) return;

	auto callWithMesh = [&](sol::protected_function& func, auto&&... args) {
		sol::protected_function_result res;
		if (mesh->GetType() == MeshTypes::TypeLight)
			res = func(static_cast<MeshLight*>(mesh), std::forward<decltype(args)>(args)...);
		else if (mesh->GetType() == MeshTypes::Type3D)
			res = func(static_cast<Mesh*>(mesh), std::forward<decltype(args)>(args)...);
		else
			res = func(mesh, std::forward<decltype(args)>(args)...);

		if (!res.valid()) {
			sol::error err = res;
			LE_CORE_ERROR(std::string("Erro Lua no Input: ") + err.what());
		}
	};

	if (event->type == SDL_EVENT_KEY_DOWN) {
		sol::protected_function func = mesh->GetLuaEnv()["EventInput"];
		if (func.valid()) {
			const char* keyName = SDL_GetKeyName(event->key.key);
			callWithMesh(func, std::string(keyName), event->key.repeat);
		}
	}else if (event->type == SDL_EVENT_MOUSE_MOTION) {
		sol::protected_function func = mesh->GetLuaEnv()["EventMouseMotion"];
		if (func.valid()) {
			callWithMesh(func, event->motion.xrel, event->motion.yrel);
		}
	}else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP) {
		sol::protected_function func = mesh->GetLuaEnv()["EventMouseButton"];
		if (func.valid()) {
			bool isPressed = (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
			callWithMesh(func, static_cast<int>(event->button.button), isPressed);
		}
	}
}

void ScriptEngine::InitLuaBindings()
{
	LE_CORE_TRACE("Binding Lua Classes....");
	m_Lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table);

	// 1. Bind do glm::vec3 (com construtores e operadores matemáticos + - *)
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

	// 2. Funções auxiliares de GLM (mix e smoothstep que você usou no Sol.cpp)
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

	// 3. Bind do Transform
	m_Lua.new_usertype<Transform>("Transform",
		"Position", &Transform::Position,
		"Rotation", &Transform::Rotation,
		"Scale", &Transform::Scale
	);
	 // materiais da mesh
	m_Lua.new_usertype<MeshMaterial>("Material",
		"ambientReflection", &MeshMaterial::ambientReflection,
		"diffuse", &MeshMaterial::diffuse,
		"specular", &MeshMaterial::specular,
		"specular_brightness", &MeshMaterial::specular_brightness,
		"baseColor", &MeshMaterial::baseColor
	);

	//colisão e física
	m_Lua.new_usertype<CollisionHit>("CollisionHit",
		"other", &CollisionHit::other,
		"normal", &CollisionHit::normal,
		"penetration", &CollisionHit::penetration
	);
	m_Lua.new_usertype<RaycastHit>("RaycastHit",
		"outHit", &RaycastHit::outHit,
		"distance", &RaycastHit::distance,
		"impactPoint", &RaycastHit::impactPoint,
		"normal", &RaycastHit::normal,
		"other", &RaycastHit::other
	);

	// 4. Bind da BaseMesh / Mesh / MeshLight
	m_Lua.new_usertype<BaseMesh>("BaseMesh",
		// Identificação e Ciclo de Vida
		"GetName", [](BaseMesh& m) { return m.GetName(); },
		"SetName", &BaseMesh::SetName,
		"Destroy", [](BaseMesh& m) { m.SetShouldDestroy(true); },
		"GetHiddenInGame", [](BaseMesh& m) { return m.GetHiddenInGame(); },
		"SetHiddenInGame", [](BaseMesh& m, bool hidden) { m.GetHiddenInGame() = hidden; },
		"GetTickEnabled", [](BaseMesh& m) { return m.GetTickEnabled(); },
		"SetTickEnabled", &BaseMesh::SetTickEnabled,
		"GetInputEnabled", [](BaseMesh& m) { return m.GetInputEnabled(); },
		"SetInputEnabled", &BaseMesh::SetInputEnabled,

		// Transform
		"GetTransform", &BaseMesh::GetTransform,
		"MarkDirty", &BaseMesh::MarkDirty,
		"GetPosition", [](BaseMesh& m) { return m.GetTransform().Position; },
		"SetPosition", [](BaseMesh& m, const glm::vec3& pos) { m.GetTransform().Position = pos; m.MarkDirty(); },
		"AddPosition", [](BaseMesh& m, const glm::vec3& delta) { m.GetTransform().Position += delta; m.MarkDirty(); },
		"GetRotation", [](BaseMesh& m) { return m.GetTransform().Rotation; },
		"SetRotation", [](BaseMesh& m, const glm::vec3& rot) { m.GetTransform().Rotation = rot; m.MarkDirty(); },
		"AddRotation", [](BaseMesh& m, const glm::vec3& delta) { m.GetTransform().Rotation += delta; m.MarkDirty(); },
		"GetScale", [](BaseMesh& m) { return m.GetTransform().Scale; },
		"SetScale", [](BaseMesh& m, const glm::vec3& scl) { m.GetTransform().Scale = scl; m.MarkDirty(); },
		"GetWorldCenter", [](BaseMesh& m) { return m.GetBoundingBox().worldCenter; },

		// Física e Colisão
		"GetVelocity", &BaseMesh::GetVelocity,
		"SetVelocity", &BaseMesh::SetVelocity,
		"AddVelocity", [](BaseMesh& m, const glm::vec3& delta) { m.GetVelocity() += delta; },
		"GetGravity", [](BaseMesh& m) { return m.GetGravity(); },
		"SetGravity", &BaseMesh::SetGravity,
		"GetCollision", [](BaseMesh& m) { return m.GetCollision(); },
		"SetCollision", [](BaseMesh& m, bool col) { m.GetCollision() = col; },
		"GetSimulatePhysics", [](BaseMesh& m) { return m.GetSimulatePhysics(); },
		"SetSimulatePhysics", [](BaseMesh& m, bool sim) { m.GetSimulatePhysics() = sim; },
		"IsColliding", &BaseMesh::IsColliding,
		"GetHits", [](BaseMesh& m) { return sol::as_table(m.GetBoundingBox().OutHits); },

		// Aparência e Material
		"GetColor", [](BaseMesh& m) { return m.GetColor(); },
		"SetColor", [](BaseMesh& m, const glm::vec3& c) { m.GetColor() = c; },
		"GetMaterial", &BaseMesh::GetMaterial,
		"SetMaterial", &BaseMesh::SetMaterial,
		"SetObj", [](BaseMesh& m, const std::string& path) { m.GetObj() = path; },
		
		"GetScript", [](BaseMesh& m, sol::this_state s) -> sol::object {
			if (m.GetLuaEnv().valid()) return sol::make_object(s, m.GetLuaEnv());
			return sol::make_object(s, sol::lua_nil);
		}
	);

	//// 4. Bind da BaseMesh / Mesh / MeshLight
	m_Lua.new_usertype<Mesh>("Mesh",
		sol::base_classes, sol::bases<BaseMesh>() // Permite usar tudo de BaseMesh!
	);

	m_Lua.new_usertype<MeshLight>("MeshLight",
		sol::base_classes, sol::bases<Mesh, BaseMesh>(),
		"SetLightColor", [](MeshLight& l, const glm::vec3& c) { l.GetLightColor() = c; },
		"GetLightColor", [](MeshLight& l) { return l.GetLightColor(); },
		"SetIntensity", [](MeshLight& l, float i) { l.GetLightIntensity() = i; },
		"GetIntensity", [](MeshLight& l) { return l.GetLightIntensity(); }
	);

	// PHYSICS!!!
	sol::table physics = m_Lua.create_named_table("Physics");
	physics.set_function("Raycast", sol::overload(
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist) {
			return PhysicsEngine::Raycast(origin, dir, maxDist, nullptr, false, false);
		},
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist, BaseMesh* ignore) {
			return PhysicsEngine::Raycast(origin, dir, maxDist, ignore, false, false);
		},
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist, BaseMesh* ignore, bool debug) {
			return PhysicsEngine::Raycast(origin, dir, maxDist, ignore, debug, false);
		},
		[](const glm::vec3& origin, const glm::vec3& dir, float maxDist, BaseMesh* ignore, bool debug, bool ignoreCol) {
			return PhysicsEngine::Raycast(origin, dir, maxDist, ignore, debug, ignoreCol);
		}
	));

	// camera, pos, rot e vetores de direção // TODO >> MODIFICAR ISSO QUANDO TERMINAR DE FAZER A CÂMERA
	sol::table camera = m_Lua.create_named_table("Camera");
	camera.set_function("GetPos", []() { return EditorApp::Get()->GetWindowProperties().CameraPos; });
	camera.set_function("SetPos", [](const glm::vec3& pos) { EditorApp::Get()->GetWindowProperties().CameraPos = pos; });
	camera.set_function("GetPitch", []() { return EditorApp::Get()->GetWindowProperties().CameraRot.x; });
	camera.set_function("GetYaw", []() { return EditorApp::Get()->GetWindowProperties().CameraRot.y; });
	camera.set_function("SetRot", [](float pitch, float yaw) {
		auto& rot = EditorApp::Get()->GetWindowProperties().CameraRot;
		rot.x = pitch;
		rot.y = yaw;
		});
	camera.set_function("GetForward", []() {
		auto& rot = EditorApp::Get()->GetWindowProperties().CameraRot;
		glm::vec3 f = glm::rotateX(glm::vec3(0.0f, 0.0f, 1.0f), glm::radians(rot.x));
		return glm::normalize(glm::rotateY(f, glm::radians(rot.y)));
		});
	camera.set_function("GetRight", []() {
		auto& rot = EditorApp::Get()->GetWindowProperties().CameraRot;
		return glm::normalize(glm::rotateY(glm::vec3(1.0f, 0.0f, 0.0f), glm::radians(rot.y)));
		});
	camera.set_function("GetForwardFlat", []() {
		auto& rot = EditorApp::Get()->GetWindowProperties().CameraRot;
		return glm::normalize(glm::rotateY(glm::vec3(0.0f, 0.0f, 1.0f), glm::radians(rot.y)));
		});
	
	//SCENE (pegar uma mesh no mundo)
	sol::table scene = m_Lua.create_named_table("Scene");
	scene.set_function("FindByName", [](const std::string& name) -> BaseMesh* {
		for (BaseMesh* m : EditorApp::GetMeshList()) {
			if (m->GetName() == name) return m;
		}
		return nullptr;
		});
	scene.set_function("GetAll", []() {
		return sol::as_table(EditorApp::GetMeshList());
		});
	scene.set_function("RestartGame", []() {
		EditorApp::Get()->RestartGame();
		});
	// pra spawnar novas instancias
	auto spawnMeshImpl = [](const std::string& name, const std::string& objPath, const glm::vec3& pos, const std::string& scriptPath) -> Mesh* {
		Mesh* newMesh = new Mesh(name);
		newMesh->GetTransform().Position = pos;
		newMesh->GetOutline() = false;
		newMesh->GetFill() = true;

		if (!objPath.empty() && objPath != "None") {
			newMesh->GetObj() = objPath;
		}

		// Carrega o OBJ, envia pra GPU e registra em m_GlobalMeshes
		EditorApp::Get()->SubmitMesh(newMesh);

		if (!scriptPath.empty()) {
			if (ScriptEngine::LoadMeshScript(newMesh, scriptPath)) {
				newMesh->GetTickEnabled() = true;
				newMesh->GetInputEnabled() = true;
			}
		}

		newMesh->MarkDirty();
		newMesh->BeginPlay();
		return newMesh;
		};

	scene.set_function("SpawnMesh", sol::overload(
		[spawnMeshImpl](const std::string& name, const std::string& objPath, const glm::vec3& pos) {
			return spawnMeshImpl(name, objPath, pos, "");
		},
		[spawnMeshImpl](const std::string& name, const std::string& objPath, const glm::vec3& pos, const std::string& scriptPath) {
			return spawnMeshImpl(name, objPath, pos, scriptPath);
		}
	));
	scene.set_function("UIBegin", [](std::string name) { ImGui::Begin(name.c_str());  });
	scene.set_function("UIText", [](std::string text) { ImGui::Text(text.c_str());  });
	scene.set_function("UIButton", [](std::string text) { return ImGui::Button(text.c_str());  });
	scene.set_function("UIEnd", []() { ImGui::End();  });

	// 5. Funções globais do Editor (ex: mudar cor de fundo ou esconder cursor)
	m_Lua.set_function("SetBGColor", [](const glm::vec3& c) { EditorApp::Get()->GetBGColor() = c; });
	m_Lua.set_function("SetHideCursor", [](bool hide) { EditorApp::Get()->SetHideCursor(hide); });
	m_Lua.set_function("IsKeyPressed", [](int scancode) { return (int)EditorApp::Get()->GetIsKeyPressed((SDL_Scancode)scancode); });
	m_Lua.set_function("IsMousePressed", [](int button) {
		SDL_MouseButtonFlags state = SDL_GetMouseState(nullptr, nullptr);
		return (state & (1u << (button - 1))) != 0; });
	m_Lua.set_function("PlaySound", sol::overload( 
		[](const std::string& path) { EditorApp::Get()->PlaySound(path.c_str()); },
		[](const std::string& path, float gain) { EditorApp::Get()->PlaySound(path.c_str(), gain); }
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
		"Space", SDL_SCANCODE_SPACE,
		"Shift", SDL_SCANCODE_LSHIFT,
		"Ctrl", SDL_SCANCODE_LCTRL,
		"Tab", SDL_SCANCODE_TAB,
		"Escape", SDL_SCANCODE_ESCAPE,
		"Up", SDL_SCANCODE_UP,
		"Down", SDL_SCANCODE_DOWN,
		"Left", SDL_SCANCODE_LEFT,
		"Right", SDL_SCANCODE_RIGHT
	);
	m_Lua.new_enum("Mouse",
		"Left", SDL_BUTTON_LEFT,
		"Middle", SDL_BUTTON_MIDDLE,
		"Right", SDL_BUTTON_RIGHT
	);

	// LOGS
	sol::table log = m_Lua.create_named_table("Log");
	log.set_function("Info", [](const std::string& msg) { LE_INFO("[LUA] " + msg); });
	log.set_function("Warn", [](const std::string& msg) { LE_WARN("[LUA] " + msg); });
	log.set_function("Error", [](const std::string& msg) { LE_ERROR("[LUA] " + msg); });

	LE_CORE_INFO("Script Engine Setup Complete!");
}