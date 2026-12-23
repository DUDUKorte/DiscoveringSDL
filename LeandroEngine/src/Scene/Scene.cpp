#include <unordered_map>
#include "Scene.h"
#include "Entity.h"
#include "Components.h"
#include "Physics/PhysicsEngine.h"
#include "Scripting/ScriptEngine.h"
#include "Renderer/Renderer3D.h"
#include "Renderer/DebugRenderer.h"
#include "Core/LeandroMath.h"

namespace LE {

	void Scene::Clear()
	{
		m_Registry.clear();
		m_Registry = entt::registry();
	}

	Entity Scene::CreateEntity(const std::string& name)
	{
		Entity entity = { m_Registry.create(), this };
		// Toda entidade nasce garantidamente com nome e Transform
		entity.AddComponent<NameComponent>(name.empty() ? "Entity" : name);
		entity.AddComponent<TransformComponent>();
// 		entity.AddComponent<PhysicsComponent>().CollisionEnabled = false;
// 		entity.GetComponent<PhysicsComponent>().SimulatePhysics = false;
		return entity;
	}

	void Scene::DestroyEntity(Entity entity)
	{
		m_Registry.destroy(entity);
	}

	Entity Scene::CloneEntity(Entity entity)
	{
		Entity newEntity = CreateEntity(entity.GetName() + "_copy");
		CopyEnttComponent<TransformComponent>(entity, newEntity);
		CopyEnttComponent<MaterialComponent>(entity, newEntity);
		CopyEnttComponent<MeshComponent>(entity, newEntity);
		CopyEnttComponent<LightComponent>(entity, newEntity);
		CopyEnttComponent<ScriptComponent>(entity, newEntity);
		CopyEnttComponent<PhysicsComponent>(entity, newEntity);
		CopyEnttComponent<RigidBodyComponent>(entity, newEntity);
		CopyEnttComponent<BoxColliderComponent>(entity, newEntity);
		return newEntity;
	}

	void Scene::OnRuntimeStart()
	{
		m_PhysicsWorld = std::make_unique<LE::PhysicsWorld>();
		m_PhysicsWorld->Init();

		auto physicsView = Reg().view<TransformComponent, RigidBodyComponent, BoxColliderComponent>();
		for (auto [entityId, TransComp, RigidBodyComp, BoxComp] : physicsView.each()) {
			glm::quat rot = glm::quat(glm::radians(TransComp.Rotation));
			RigidBodyComp.RuntimeBodyId = m_PhysicsWorld->CreateBoxBody(TransComp.Position, rot, TransComp.Scale, RigidBodyComp, BoxComp, static_cast<uint64_t>(static_cast<uint32_t>(entityId)));
		}

		m_PhysicsWorld->OptimizeBroadPhase();
	}

	void Scene::OnRuntimeStop()
	{
		if (m_PhysicsWorld) {
			m_PhysicsWorld->Shutdown();
			m_PhysicsWorld.reset();

			auto physicsView = Reg().view<RigidBodyComponent>();
			for (auto [entityId, RigidBodyComp] : physicsView.each()) {
				RigidBodyComp.RuntimeBodyId = 0xFFFFFFFF;
			}
		}
	}

	template <typename Component>
	void LE::Scene::CopyEnttComponent(Entity srcEntity, Entity& dstEntity)
	{
		if (srcEntity.HasComponent<Component>()) {
			if (!dstEntity.HasComponent<Component>()) {
				dstEntity.AddComponent<Component>();
				dstEntity.GetComponent<Component>() = srcEntity.GetComponent<Component>();
			}
		}
	}

	void Scene::OnUpdateEditor(float deltaTime, LE::Camera* editorCamera)
	{
		/// PHYSICS ENGINE TICK
		//LE::PhysicsEngine::UpdateAndCheckCollision(this);
		auto physicsEntt = Reg().view<LE::TransformComponent, LE::BoxColliderComponent>();
		for (auto [entityID, transComp, boxColComp] : physicsEntt.each()) {
			LE::DebugRenderer::DrawBox(
				transComp.Position,
				glm::quat(glm::radians(transComp.Rotation)),
				transComp.Scale,
				boxColComp.HalfExtends,
				boxColComp.Offset,
				boxColComp.IsTrigger ? glm::vec4(1.0f, 0.85f, 0.1f, 1.0f) : glm::vec4(0.15f, 0.95f, 0.35f, 1.0f)
			);
		}

		// 1. Coleta apenas entidades que têm Transform + Light (zero wasted iterations)
		std::vector<LE::GPULight> frameLights;
		auto viewLights = Reg().view<LE::TransformComponent, LE::LightComponent>();
		for (auto [entityID, transformComp, lightComp] : viewLights.each()) {
			LE::GPULight gpuLight;
			gpuLight.posAndType = glm::vec4(transformComp.Position, static_cast<float>(lightComp.Type));
			gpuLight.colorAndMaxDist = glm::vec4(lightComp.Color * lightComp.Intensity, lightComp.MaxDistance);
			frameLights.push_back(gpuLight);
		}
		LE::Renderer3D::SubmitLights(frameLights);


		// 2. Renderiza apenas entidades que têm Transform + Mesh
		auto viewMeshes = Reg().view<LE::MeshComponent, LE::TransformComponent>();
		for (auto [entityID, meshComp, transComp] : viewMeshes.each()) {
			if (!meshComp.Visible) { continue; }

			// Se tiver MaterialComponent, usa ele; senão usa um material padrão
			MaterialComponent matComp = m_Registry.all_of<MaterialComponent>(entityID)
				? m_Registry.get<MaterialComponent>(entityID)
				: MaterialComponent{};
			LE::Renderer3D::DrawMeshGPU(meshComp.RawMesh, transComp.GetTransform(), matComp);
		}

		// 3. deletar todas as entities marcadas pra deletar
		auto viewDel = Reg().view<LE::DeleteEntt>();
		for (auto [entityID, DelComp] : viewDel.each()) {
			DestroyEntity({ entityID, this });
		}
	}

	void Scene::OnUpdateRuntime(float deltaTime)
	{
		// 1. Rodar scripts Lua: m_Registry.view<ScriptComponent>()
		// 2. Rodar física:       m_Registry.view<TransformComponent, ColliderComponent>()
		// 3. Renderizar cena usando a câmera ativa do jogo

		// ENTITIES TICK
		auto enttView = Reg().view<LE::ScriptComponent>();
		for (auto [entityID, scriptComp] : enttView.each()) {
			if (scriptComp.TickEnabled) {
				LE::ScriptEngine::OnTick({entityID, this}, deltaTime);
			}
		}

		/// PHYSICS ENGINE TICK
		if (m_PhysicsWorld) {
			m_PhysicsWorld->Step(deltaTime);

			auto physicsEntt = Reg().view<LE::TransformComponent, LE::RigidBodyComponent>();
			for (auto [entityID, transComp, rigidbodyComp] : physicsEntt.each()) {
				if (rigidbodyComp.Type != MotionType::Dynamic || rigidbodyComp.RuntimeBodyId == 0xFFFFFFFF) { continue; }
				if (!m_PhysicsWorld->IsBodyActive(rigidbodyComp.RuntimeBodyId)) { continue; }

				glm::vec3 newPos;
				glm::quat newRot;

				m_PhysicsWorld->GetBodyTransform(rigidbodyComp.RuntimeBodyId, newPos, newRot);
				transComp.Position = newPos;
				transComp.Rotation = glm::degrees(glm::eulerAngles(newRot));
			}

			// DRAW DEBUGS
			m_PhysicsWorld->DrawDebug();
		}

		LE::PhysicsEngine::UpdateAndCheckCollision(this);
		LE::PhysicsEngine::ResolvePhysics(this);

		// 1. Coleta apenas entidades que têm Transform + Light (zero wasted iterations)
		std::vector<LE::GPULight> frameLights;
		auto viewLights = Reg().view<LE::TransformComponent, LE::LightComponent>();
		for (auto [entityID, transformComp, lightComp] : viewLights.each()) {
			LE::GPULight gpuLight;
			gpuLight.posAndType = glm::vec4(transformComp.Position, static_cast<float>(lightComp.Type));
			gpuLight.colorAndMaxDist = glm::vec4(lightComp.Color * lightComp.Intensity, lightComp.MaxDistance);
			frameLights.push_back(gpuLight);
		}
		LE::Renderer3D::SubmitLights(frameLights);


		// 2. Renderiza apenas entidades que têm Transform + Mesh
		auto viewMeshes = Reg().view<LE::MeshComponent, LE::TransformComponent>();
		for (auto [entityID, meshComp, transComp] : viewMeshes.each()) {
			if (!meshComp.Visible) { continue; }

			// Se tiver MaterialComponent, usa ele; senão usa um material padrão
			MaterialComponent matComp = m_Registry.all_of<MaterialComponent>(entityID)
				? m_Registry.get<MaterialComponent>(entityID)
				: MaterialComponent{};
			LE::Renderer3D::DrawMeshGPU(meshComp.RawMesh, transComp.GetTransform(), matComp);
		}

		LE::ScriptEngine::FlushPendingDestroys();
	}

	template<typename Component>
	static void CopyComponent(
		entt::registry& dst,
		entt::registry& src,
		const std::unordered_map<entt::entity, entt::entity>& enttMap)
	{
		auto view = src.view<Component>();
		for (auto srcEntity : view) {
			auto it = enttMap.find(srcEntity);
			if (it == enttMap.end()) continue;

			auto& srcComponent = src.get<Component>(srcEntity);
			dst.emplace_or_replace<Component>(it->second, srcComponent);
		}
	}

	std::unique_ptr<Scene> Scene::Copy(Scene* other)
	{
		if (!other) return nullptr;

		auto newScene = std::make_unique<Scene>();
		auto& srcRegistry = other->m_Registry;
		auto& dstRegistry = newScene->m_Registry;

		std::unordered_map<entt::entity, entt::entity> enttMap;

		// 1. Cria as entidades equivalentes na cena nova e mapeia ID antigo -> ID novo
		auto nameView = srcRegistry.view<NameComponent>();
		for (auto [srcEntity, nameComp] : nameView.each()) {
			Entity newEntity = newScene->CreateEntity(nameComp.Name);
			enttMap[srcEntity] = (entt::entity)newEntity;
		}

		// 2. Copia cada componente (sempre que criar um componente novo, adicione uma linha aqui)
		CopyComponent<TransformComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<MaterialComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<MeshComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<LightComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<ScriptComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<PhysicsComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<RigidBodyComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<BoxColliderComponent>(dstRegistry, srcRegistry, enttMap);

		// 3. Limpa hits da cena original para não carregar IDs de entidades da outra cena
		for (auto [id, physComp] : dstRegistry.view<PhysicsComponent>().each()) {
			physComp.BB.OutHits.clear();
		}

		return newScene;
	}

}