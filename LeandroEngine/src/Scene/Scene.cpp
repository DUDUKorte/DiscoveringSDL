#include <unordered_map>
#include "Scene.h"
#include "Entity.h"
#include "Components.h"
#include "Physics/PhysicsEngine.h"
#include "Scripting/ScriptEngine.h"
#include "Renderer/Renderer3D.h"
#include "Core/LeandroMath.h"

namespace LE {

	Scene::Scene()
	{
		auto connect = [this]<typename T>() {
			m_Registry.on_construct<T>().connect<&Scene::OnPhysicsComponentConstruct>(this);
			m_Registry.on_destroy<T>().connect<&Scene::OnPhysicsComponentDestroy>(this);
		};

		connect.operator()<RigidBodyComponent>();
		connect.operator()<BoxColliderComponent>();
		connect.operator()<SphereColliderComponent>();
		connect.operator()<CapsuleColliderComponent>();
		connect.operator()<MeshColliderComponent>();
	}

	void Scene::Clear()
	{
		m_Registry.clear();
		OnRuntimeStop();

		//m_Registry = entt::registry();
	}

	void Scene::MarkPhysicsDirty(entt::entity entity)
	{
		m_DirtyPhysicsEntities.insert(entity);
	}

	void Scene::OnPhysicsComponentConstruct(entt::registry&, entt::entity entity)
	{
		m_DirtyPhysicsEntities.insert(entity);
	}

	void Scene::OnPhysicsComponentDestroy(entt::registry&, entt::entity entity)
	{
		if (m_PhysicsWorld) {
			m_PhysicsWorld->DestroyBody(static_cast<uint32_t>(entity));
		}

		m_DirtyPhysicsEntities.insert(entity);
	}

	void Scene::RebuildEntityPhysics(entt::entity entity)
	{
		if (!m_PhysicsWorld) { return; }

		uint32_t id = static_cast<uint32_t>(entity);
		m_PhysicsWorld->DestroyBody(id);

		if (!m_Registry.valid(entity) || !m_Registry.all_of<TransformComponent>(entity)) {
			return;
		}

		const auto& t = m_Registry.get<TransformComponent>(entity);
		glm::quat rot = glm::quat(glm::radians(t.Rotation));

		// Se não tiver RigidBodyComponent, trata como Static (igual Unity/Unreal)
		RigidBodyComponent rb = m_Registry.all_of<RigidBodyComponent>(entity)
			? m_Registry.get<RigidBodyComponent>(entity)
			: RigidBodyComponent{};

		if (m_Registry.all_of<BoxColliderComponent>(entity)) {
			m_PhysicsWorld->CreateBoxBody(id, t.Position, rot, t.Scale, rb, m_Registry.get<BoxColliderComponent>(entity));
		}
		else if (m_Registry.all_of<SphereColliderComponent>(entity)) {
			m_PhysicsWorld->CreateSphereBody(id, t.Position, rot, t.Scale, rb, m_Registry.get<SphereColliderComponent>(entity));
		}
		else if (m_Registry.all_of<CapsuleColliderComponent>(entity)) {
			m_PhysicsWorld->CreateCapsuleBody(id, t.Position, rot, t.Scale, rb, m_Registry.get<CapsuleColliderComponent>(entity));
		}
		else if (m_Registry.all_of<MeshColliderComponent>(entity)) {
			m_PhysicsWorld->CreateMeshBody(id, t.Position, rot, t.Scale, rb, m_Registry.get<MeshColliderComponent>(entity));
		}
	}

	void Scene::FlushDirtyPhysicsEntities()
	{
		if (!m_PhysicsWorld || m_DirtyPhysicsEntities.empty()) { return; }
		for (entt::entity e : m_DirtyPhysicsEntities) {
			RebuildEntityPhysics(e);
		}
		m_DirtyPhysicsEntities.clear();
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
		CopyEnttComponent<SphereColliderComponent>(entity, newEntity);
		CopyEnttComponent<CapsuleColliderComponent>(entity, newEntity);
		CopyEnttComponent<MeshColliderComponent>(entity, newEntity);
		return newEntity;
	}

	void Scene::OnRuntimeStart()
	{
		m_PhysicsWorld = std::make_unique<LE::PhysicsWorld>();
		m_PhysicsWorld->Init();
		m_DirtyPhysicsEntities.clear();

		// Constrói todos os corpos presentes na cena
		for (auto entity : m_Registry.view<TransformComponent>()) {
			RebuildEntityPhysics(entity);
		}
		m_PhysicsWorld->OptimizeBroadPhase();
	}

	void Scene::OnRuntimeStop()
	{
		if (m_PhysicsWorld) {
			m_PhysicsWorld->Shutdown();
			m_PhysicsWorld.reset();
			m_DirtyPhysicsEntities.clear();

			//auto physicsView = Reg().view<RigidBodyComponent>();
			//for (auto [entityId, RigidBodyComp] : physicsView.each()) {
			//	RigidBodyComp.RuntimeBodyId = 0xFFFFFFFF;
			//}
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
		if (!m_PhysicsWorld) {
			OnRuntimeStart();
		}

		FlushDirtyPhysicsEntities();

		/// PHYSICS ENGINE TICK
		if (m_PhysicsWorld) {
			for (auto [entityID, transComp] : Reg().view<TransformComponent>().each()) {
				uint32_t id = static_cast<uint32_t>(entityID);
				if (m_PhysicsWorld->HasBody(id)) {
					glm::quat rot = glm::quat(glm::radians(transComp.Rotation));
					m_PhysicsWorld->SetBodyTransform(id, transComp.Position, rot);
				}
			}

			// DRAW DEBUGS
			if (LE::Renderer3D::DebugDrawEnabled) {
				m_PhysicsWorld->DrawDebug();
			}
		}
	}

	void Scene::OnUpdateRuntime(float deltaTime)
	{
		// ENTITIES TICK
		auto enttView = Reg().view<LE::ScriptComponent>();
		for (auto [entityID, scriptComp] : enttView.each()) {
			if (scriptComp.TickEnabled) {
				LE::ScriptEngine::OnTick({entityID, this}, deltaTime);
			}
		}

		/// PHYSICS ENGINE TICK
		if (m_PhysicsWorld) {
			FlushDirtyPhysicsEntities();
			m_PhysicsWorld->Step(deltaTime);

			auto physicsEntt = Reg().view<LE::TransformComponent, LE::RigidBodyComponent>();
			for (auto [entityID, transComp, rigidbodyComp] : physicsEntt.each()) {
				if (rigidbodyComp.Type != MotionType::Dynamic) { continue; }
				if (!m_PhysicsWorld->IsBodyActive(static_cast<uint32_t>(entityID))) { continue; }

				glm::vec3 newPos;
				glm::quat newRot;

				m_PhysicsWorld->GetBodyTransform(static_cast<uint32_t>(entityID), newPos, newRot);
				transComp.Position = newPos;
				transComp.Rotation = glm::degrees(glm::eulerAngles(newRot));
			}

			// DRAW DEBUGS // TODO : COLOCAR & SIMULATE GAME AQUI
			if (LE::Renderer3D::DebugDrawEnabled) {
				//m_PhysicsWorld->DrawDebug();
			}
		}

		LE::ScriptEngine::FlushPendingDestroys();
	}

	void Scene::OnRender(LE::Camera* editorCamera)
	{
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

		// 3. Renderiza os debugs
		LE::Renderer3D::DrawPhysicsDebug();

		// 4. deletar todas as entities marcadas pra deletar
		auto viewDel = Reg().view<LE::DeleteEntt>();
		for (auto [entityID, DelComp] : viewDel.each()) {
			DestroyEntity({ entityID, this });
		}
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
		CopyComponent<SphereColliderComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<CapsuleColliderComponent>(dstRegistry, srcRegistry, enttMap);
		CopyComponent<MeshColliderComponent>(dstRegistry, srcRegistry, enttMap);

		// 3. Limpa hits da cena original para não carregar IDs de entidades da outra cena
		for (auto [id, physComp] : dstRegistry.view<PhysicsComponent>().each()) {
			physComp.BB.OutHits.clear();
		}

		return newScene;
	}

}