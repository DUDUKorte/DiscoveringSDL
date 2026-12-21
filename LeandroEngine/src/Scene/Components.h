#pragma once
#include <string>
#include "Physics/BoundingBox.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Assets/MeshAsset.h"

namespace LE {

	struct NameComponent {
		std::string Name;

		NameComponent() = default;
		NameComponent(const std::string& name) : Name(name) {}
	};

	struct TransformComponent {
		glm::vec3 Position = { 0.0f, 0.0f, 0.0f };
		glm::vec3 Rotation = { 0.0f, 0.0f, 0.0f }; // em graus
		glm::vec3 Scale = { 1.0f, 1.0f, 1.0f };

		TransformComponent() = default;
		TransformComponent(const glm::vec3& position) : Position(position) {}

		glm::mat4 GetTransform() const {
			glm::mat4 mat = glm::translate(glm::mat4(1.0f), Position);
			// TODO: Verificar se isso é igual fazer o rotate direto
			mat = glm::rotate(mat, glm::radians(Rotation.x), { 1.0f, 0.0f, 0.0f });
			mat = glm::rotate(mat, glm::radians(Rotation.y), { 0.0f, 1.0f, 0.0f });
			mat = glm::rotate(mat, glm::radians(Rotation.z), { 0.0f, 0.0f, 1.0f });
			return glm::scale(mat, Scale);
		}
	};

	struct MaterialComponent {
		glm::vec3 BaseColor = { 0.8f, 0.8f, 0.8f };
		float Ambient = 0.2f; // ka
		float Diffuse = 0.7f; // kd
		float Specular = 0.5f; // ks
		float Shininess = 32.0f; // n
		bool AffectedByLights = true;
		bool MaterialOverride = false;
		std::vector<std::shared_ptr<TextureAsset>> TextureOverrides = {};
	};

	struct MeshComponent {
		std::string ObjPath = "None";
		bool HiddenInGame = false;
		bool Visible = true;
		std::shared_ptr<MeshAsset> RawMesh;
	};

	enum class LightType {
		Directional = 0,
		Point = 1
	};

	struct LightComponent {
		LightType Type = LightType::Point;
		glm::vec3 Color = { 1.0f, 1.0f, 1.0f };
		float Intensity = 1.0f;
		float MaxDistance = 500.0f;
	};

	// Pronto para plugar PhysicsEngine e ScriptEngine na sequência:
	struct ScriptComponent {
		std::string ScriptPath;
		bool TickEnabled = false;
		bool InputEnabled = false;
	};
	 
	struct PhysicsComponent {
		bool SimulatePhysics = false;
		bool CollisionEnabled = true;
		CollisionChannel Channel = CollisionChannel::WorldStatic;
		glm::vec3 Velocity = { 0.0f, 0.0f, 0.0f };
		BoundingBox BB;

		bool IsColliding() const { return !BB.OutHits.empty(); }
	};

	// componente usado pra deletar as entidades
	struct DeleteEntt {
		bool deleted = false;
	};

}