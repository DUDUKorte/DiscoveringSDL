#include "Scene.h"
#include "Entity.h"
#include "Components.h"
#include "Renderer/Renderer3D.h"

namespace LE {

	Entity Scene::CreateEntity(const std::string& name)
	{
		Entity entity = { m_Registry.create(), this };
		// Toda entidade nasce garantidamente com nome e Transform
		entity.AddComponent<NameComponent>(name.empty() ? "Entity" : name);
		entity.AddComponent<TransformComponent>();
		return entity;
	}

	void Scene::DestroyEntity(Entity entity)
	{
		m_Registry.destroy(entity);
	}

	void Scene::OnUpdateEditor(float ts, Camera* editorCamera)
	{
		// 1. Coleta apenas entidades que têm Transform + Light (zero wasted iterations)
		auto lightView = m_Registry.view<TransformComponent, LightComponent>();
		for (auto [entity, transform, light] : lightView.each()) {
			// Renderer3D::SubmitLight(transform.Position, light);
		}

		// 2. Renderiza apenas entidades que têm Transform + Mesh
		auto meshView = m_Registry.view<TransformComponent, MeshComponent>();
		for (auto [entity, transform, mesh] : meshView.each()) {
			// Se tiver MaterialComponent, usa ele; senão usa um material padrão
			MaterialComponent mat = m_Registry.all_of<MaterialComponent>(entity)
				? m_Registry.get<MaterialComponent>(entity)
				: MaterialComponent{};

			// Renderer3D::DrawMesh(transform.GetTransform(), mesh, mat);
		}
	}

	void Scene::OnUpdateRuntime(float ts)
	{
		// 1. Rodar scripts Lua: m_Registry.view<ScriptComponent>()
		// 2. Rodar física:       m_Registry.view<TransformComponent, ColliderComponent>()
		// 3. Renderizar cena usando a câmera ativa do jogo
	}

}