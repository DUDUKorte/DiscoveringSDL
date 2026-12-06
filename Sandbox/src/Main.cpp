#include <LeandroEditor.h>
#include <imgui_impl_sdl3.h>
#include <imgui.h>
#include "Assets/AssetManager.h"

class EditorLayer : public LE::Layer {
public:
	EditorLayer() : Layer("MainLayer") {
		// O INIT AQUI
		m_Camera = new Camera(0.1f, 100000.0f, 60.0f, LE::Renderer3D::UsePerspective);
		m_BgColor = { 0.2f, 0.2f, 0.2f };
		m_ActiveScene = std::make_unique<LE::Scene>();

		auto dino = m_ActiveScene->CreateEntity("T-Rex");
		dino.GetComponent<LE::TransformComponent>().Scale = { 30.0f, 30.0f, 30.0f };
		dino.AddComponent<LE::MeshComponent>().ObjPath = "./Assets/dino.obj";
		dino.AddComponent<LE::MaterialComponent>().BaseColor = { 1.0f, 0.4f, 0.4f };

		dino.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/dino.obj");
	}

	void OnUpdate(float ts) override {
		// App Iterate entra aqui
		// Renderer3D:
		LE::Renderer3D::BeginScene(m_Camera, m_BgColor);

		auto view = m_ActiveScene->Reg().view<LE::MeshComponent, LE::TransformComponent, LE::MaterialComponent>();
		for (auto [entityID, meshComp, transComp, matComp] : view.each()) {
			LE::Renderer3D::DrawMeshGPU(meshComp.RawMesh, transComp.GetTransform(), matComp);
		}

		LE::Renderer3D::EndScene();
	}

	virtual void OnImGuiRender() override {
		// aqui seria tudo do imgui (o render e tal)
		ImGui::Begin("Outliner");

		if (ImGui::BeginChild("Mesh Tree", ImVec2(0, 200), true)) {

			// Percorre todas as entidades da cena pegando o ID e o nome de cada uma
			auto view = m_ActiveScene->Reg().view<LE::NameComponent>();
			for (auto [entityID, tagComp] : view.each()) {
				LE::Entity entity{ entityID, m_ActiveScene.get() };

				ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
				if (m_SelectedEntity == entity) {
					node_flags |= ImGuiTreeNodeFlags_Selected;
				}

				// Converte o ID numérico da entidade em void* pro ImGui usar como chave única
				bool nodeOpen = ImGui::TreeNodeEx(
					(void*)(uintptr_t)(uint32_t)entity,
					node_flags,
					"%s",
					entity.GetName().c_str()
				);

				if (ImGui::IsItemClicked()) {
					m_SelectedEntity = entity;
				}

				if (nodeOpen) {
					// Futuramente, os filhos (hierarquia pai/filho) entram aqui
					ImGui::TreePop();
				}
			}

		}
		ImGui::EndChild();

		// Exemplo rápido de botão pra testar criar novas entidades no Outliner
		if (ImGui::Button("Create Entity")) {
			m_SelectedEntity = m_ActiveScene->CreateEntity("New Entity");
		}

		ImGui::End();
	}

	void OnEvent(SDL_Event* event) override {

		// imgui lida primeiro com os eventos
		ImGui_ImplSDL3_ProcessEvent(event);
		if (ImGui::GetIO().WantCaptureMouse) { return; }

		// resto dos eventos

	}

private:
	Camera* m_Camera = nullptr;
	std::unique_ptr<LE::Scene> m_ActiveScene;
	LE::Entity m_SelectedEntity;
	glm::vec3 m_BgColor = { 0.2f, 0.2f, 0.2f };
};

class Sandbox : public LE::LeandroApplication {
public:
	Sandbox() {
		PushLayer(new EditorLayer());
	}

	~Sandbox() override {

	}

};

LE::LeandroApplication* CreateApplication() {
	return new Sandbox();
}