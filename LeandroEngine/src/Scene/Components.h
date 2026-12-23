#pragma once
#include <string>
#include "Physics/BoundingBox.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Assets/MeshAsset.h"
#include "Core/LeandroMath.h"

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
			glm::mat4 mat = glm::translate(glm::mat4(1.0f), Position) * glm::mat4_cast(glm::quat(glm::radians(Rotation)));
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



	/// <summary>
	/// PHYSICS RELATED COMPONENTS
	/// </summary>
		
	enum class MotionType {
		Static = 0,		// chao parede e os krl 
		Kinematic,		// se move, mas n é afetado pela gravidade (código)
		Dynamic			// os bglh q voa e cai né
	};

	struct RigidBodyComponent {
		MotionType Type = MotionType::Static;
		float Mass = 1.0f; // kilos
		float Friction = 0.5f; // 0 é gelo, 1 é tipo borracha
		float Restitution = 0.0f; // 0 não quica 1 quica mt (láele)
		float GravityFactor = 1.0f; // me recuso
		bool LockRotationX = false;
		bool LockRotationY = false;
		bool LockRotationZ = false;
		uint32_t RuntimeBodyId = 0xFFFFFFFF; /// JPH::BodyID::cInvalidBodyID convertido em número
	};

	struct BoxColliderComponent {
		glm::vec3 HalfExtends = { 0.5f, 0.5f, 0.5f };
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		bool IsTrigger = false;
	};

	struct SphereColliderComponent {
		float Radius = 5.0f;
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		bool IsTrigger = false;
	};

	struct CapsuleColliderComponent {
		float Radius = 5.0f;
		float HalfHeight = 10.0f;
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		bool IsTrigger = false;
	};

	struct MeshColliderComponent {
		std::shared_ptr<MeshAsset> Mesh = nullptr;
		bool IsTrigger = false;
	};

	// logo logo ficará deprecated huaisdhiasuhdia
	struct PhysicsComponent {
		bool SimulatePhysics = false;
		bool CollisionEnabled = true;
		CollisionChannel Channel = CollisionChannel::WorldStatic;
		glm::vec3 Velocity = { 0.0f, 0.0f, 0.0f };
		BoundingBox BB;

		bool IsColliding() const { return !BB.OutHits.empty(); }
	};






	// componente usado pra deletar as entidades, deixa isso aqui quieto no canto
	struct DeleteEntt {
		bool deleted = false;
	};

}