#include "SceneSerializer.h"
#include "Scene.h"
#include "Entity.h"
#include "Components.h"
#include "Assets/AssetManager.h"
#include "Physics/PhysicsEngine.h"
#include "Core/Log.h"

#include <nlohmann/json.hpp>
#include <fstream>

namespace LE {

	using json = nlohmann::json;

	static json Vec3ToJson(const glm::vec3& v) {
		return json::array({ v.x, v.y, v.z });
	}

	static glm::vec3 JsonToVec3(const json& j, const glm::vec3& fallback = glm::vec3(0.0f)) {
		if (!j.is_array() || j.size() < 3) return fallback;
		return glm::vec3(j[0].get<float>(), j[1].get<float>(), j[2].get<float>());
	}

	bool SceneSerializer::Serialize(Scene* scene, const std::string& filepath)
	{
		if (!scene || filepath.empty()) return false;

		json root;
		root["Scene"] = "Untitled";
		root["Entities"] = json::array();

		auto& reg = scene->Reg();
		auto view = reg.view<NameComponent>();

		for (auto entityID : view) {
			Entity entity(entityID, scene);
			json entityJson;

			// Name
			entityJson["NameComponent"] = {
				{ "Name", entity.GetComponent<NameComponent>().Name }
			};

			// Transform
			if (entity.HasComponent<TransformComponent>()) {
				const auto& tc = entity.GetComponent<TransformComponent>();
				entityJson["TransformComponent"] = {
					{ "Position", Vec3ToJson(tc.Position) },
					{ "Rotation", Vec3ToJson(tc.Rotation) },
					{ "Scale",    Vec3ToJson(tc.Scale) }
				};
			}

			// Material
			if (entity.HasComponent<MaterialComponent>()) {
				const auto& mc = entity.GetComponent<MaterialComponent>();
				entityJson["MaterialComponent"] = {
					{ "BaseColor",        Vec3ToJson(mc.BaseColor) },
					{ "Ambient",          mc.Ambient },
					{ "Diffuse",          mc.Diffuse },
					{ "Specular",         mc.Specular },
					{ "Shininess",        mc.Shininess },
					{ "AffectedByLights", mc.AffectedByLights }
				};
			}

			// Mesh
			if (entity.HasComponent<MeshComponent>()) {
				const auto& mesh = entity.GetComponent<MeshComponent>();
				entityJson["MeshComponent"] = {
					{ "ObjPath",      mesh.ObjPath },
					{ "HiddenInGame", mesh.HiddenInGame },
					{ "Visible",      mesh.Visible }
				};
			}

			// Light
			if (entity.HasComponent<LightComponent>()) {
				const auto& light = entity.GetComponent<LightComponent>();
				entityJson["LightComponent"] = {
					{ "Type",        static_cast<int>(light.Type) },
					{ "Color",       Vec3ToJson(light.Color) },
					{ "Intensity",   light.Intensity },
					{ "MaxDistance", light.MaxDistance }
				};
			}

			// Script
			if (entity.HasComponent<ScriptComponent>()) {
				const auto& sc = entity.GetComponent<ScriptComponent>();
				entityJson["ScriptComponent"] = {
					{ "ScriptPath",   sc.ScriptPath },
					{ "TickEnabled",  sc.TickEnabled },
					{ "InputEnabled", sc.InputEnabled }
				};
			}

			// Physics
			if (entity.HasComponent<PhysicsComponent>()) {
				const auto& pc = entity.GetComponent<PhysicsComponent>();
				entityJson["PhysicsComponent"] = {
					{ "SimulatePhysics",  pc.SimulatePhysics },
					{ "CollisionEnabled", pc.CollisionEnabled },
					{ "Channel",          static_cast<int>(pc.Channel) },
					{ "LocalMin",         Vec3ToJson(pc.BB.localMin) },
					{ "LocalMax",         Vec3ToJson(pc.BB.localMax) },
					{ "Offset",           Vec3ToJson(pc.BB.offset) },
					{ "SizeScale",        Vec3ToJson(pc.BB.sizeScale) },
					{ "ShowDebug",        pc.BB.ShowDebug }
				};
			}

			root["Entities"].push_back(entityJson);
		}

		std::ofstream file(filepath);
		if (!file.is_open()) {
			LE_CORE_ERROR("Falha ao abrir arquivo para salvar cena: " + filepath);
			return false;
		}

		file << root.dump(4);
		file.close();

		LE_CORE_INFO("Cena salva com sucesso em: " + filepath);
		return true;
	}

	bool SceneSerializer::Deserialize(Scene* scene, const std::string& filepath)
	{
		if (!scene || filepath.empty()) return false;

		std::ifstream file(filepath);
		if (!file.is_open()) {
			LE_CORE_ERROR("Falha ao abrir arquivo de cena: " + filepath);
			return false;
		}

		json root;
		try {
			root = json::parse(file);
		}
		catch (const std::exception& e) {
			LE_CORE_ERROR(std::string("Erro ao ler JSON da cena: ") + e.what());
			return false;
		}

		if (!root.contains("Entities") || !root["Entities"].is_array()) {
			LE_CORE_ERROR("Arquivo de cena invalido (sem array 'Entities'): " + filepath);
			return false;
		}

		for (const auto& entityJson : root["Entities"]) {
			std::string name = "Entity";
			if (entityJson.contains("NameComponent")) {
				name = entityJson["NameComponent"].value("Name", "Entity");
			}

			Entity entity = scene->CreateEntity(name);

			// Transform (ja criado pelo CreateEntity)
			if (entityJson.contains("TransformComponent")) {
				const auto& j = entityJson["TransformComponent"];
				auto& tc = entity.GetComponent<TransformComponent>();
				tc.Position = JsonToVec3(j.value("Position", json::array()), { 0.0f, 0.0f, 0.0f });
				tc.Rotation = JsonToVec3(j.value("Rotation", json::array()), { 0.0f, 0.0f, 0.0f });
				tc.Scale = JsonToVec3(j.value("Scale", json::array()), { 1.0f, 1.0f, 1.0f });
			}

			// Material
			if (entityJson.contains("MaterialComponent")) {
				const auto& j = entityJson["MaterialComponent"];
				auto& mc = entity.AddComponent<MaterialComponent>();
				mc.BaseColor = JsonToVec3(j.value("BaseColor", json::array()), { 0.8f, 0.8f, 0.8f });
				mc.Ambient = j.value("Ambient", 0.2f);
				mc.Diffuse = j.value("Diffuse", 0.7f);
				mc.Specular = j.value("Specular", 0.5f);
				mc.Shininess = j.value("Shininess", 32.0f);
				mc.AffectedByLights = j.value("AffectedByLights", true);
			}

			// Mesh (carrega automaticamente via cache do AssetManager)
			if (entityJson.contains("MeshComponent")) {
				const auto& j = entityJson["MeshComponent"];
				auto& mesh = entity.AddComponent<MeshComponent>();
				mesh.ObjPath = j.value("ObjPath", "None");
				mesh.HiddenInGame = j.value("HiddenInGame", false);
				mesh.Visible = j.value("Visible", true);

				if (!mesh.ObjPath.empty() && mesh.ObjPath != "None") {
					mesh.RawMesh = AssetManager::LoadMesh(mesh.ObjPath);
				}
			}

			// Light
			if (entityJson.contains("LightComponent")) {
				const auto& j = entityJson["LightComponent"];
				auto& light = entity.AddComponent<LightComponent>();
				light.Type = static_cast<LightType>(j.value("Type", 1));
				light.Color = JsonToVec3(j.value("Color", json::array()), { 1.0f, 1.0f, 1.0f });
				light.Intensity = j.value("Intensity", 1.0f);
				light.MaxDistance = j.value("MaxDistance", 500.0f);
			}

			// Script (guarda caminho e flags; o Lua compila ao dar Play)
			if (entityJson.contains("ScriptComponent")) {
				const auto& j = entityJson["ScriptComponent"];
				auto& sc = entity.AddComponent<ScriptComponent>();
				sc.ScriptPath = j.value("ScriptPath", "");
				sc.TickEnabled = j.value("TickEnabled", false);
				sc.InputEnabled = j.value("InputEnabled", false);
			}

			// Physics
			if (entityJson.contains("PhysicsComponent")) {
				const auto& j = entityJson["PhysicsComponent"];
				auto& pc = entity.HasComponent<PhysicsComponent>() ? entity.GetComponent<PhysicsComponent>() : entity.AddComponent<PhysicsComponent>();
				pc.SimulatePhysics = j.value("SimulatePhysics", false);
				pc.CollisionEnabled = j.value("CollisionEnabled", true);
				pc.Channel = static_cast<CollisionChannel>(j.value("Channel", 0));

				pc.BB.localMin = JsonToVec3(j.value("LocalMin", json::array()), { -0.5f, -0.5f, -0.5f });
				pc.BB.localMax = JsonToVec3(j.value("LocalMax", json::array()), { 0.5f,  0.5f,  0.5f });
				pc.BB.offset = JsonToVec3(j.value("Offset", json::array()), { 0.0f,  0.0f,  0.0f });
				pc.BB.sizeScale = JsonToVec3(j.value("SizeScale", json::array()), { 1.0f,  1.0f,  1.0f });
				pc.BB.ShowDebug = j.value("ShowDebug", true);

				// Se tiver malha carregada, sincroniza os limites reais dela
				if (entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().RawMesh) {
					pc.BB.localMin = entity.GetComponent<MeshComponent>().RawMesh->LocalMin;
					pc.BB.localMax = entity.GetComponent<MeshComponent>().RawMesh->LocalMax;
				}

				PhysicsEngine::UpdateWorldBB(pc, entity.GetComponent<TransformComponent>());
			}
		}

		LE_CORE_INFO("Cena carregada com sucesso de: " + filepath);
		return true;
	}

}
