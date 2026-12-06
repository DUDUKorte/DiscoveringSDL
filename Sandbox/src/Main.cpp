#include <LeandroEditor.h>
#include <imgui_impl_sdl3.h>
#include <imgui.h>

#include "ControlPanel.h"
#include "InspectorPanel.h"

class EditorLayer : public LE::Layer {
public:
	EditorLayer() : Layer("MainLayer") {
		// O INIT AQUI
		m_Camera = new Camera(0.1f, 100000.0f, 60.0f, LE::Renderer3D::UsePerspective);
		m_BgColor = { 0.2f, 0.2f, 0.2f };
		m_ActiveScene = std::make_unique<LE::Scene>();

		auto dino = m_ActiveScene->CreateEntity("T-Rex");
		dino.GetComponent<LE::TransformComponent>().Scale = { 1.0f, 1.0f, 1.0f };
		dino.AddComponent<LE::MeshComponent>().ObjPath = "./Assets/joel.obj";
		dino.AddComponent<LE::MaterialComponent>().BaseColor = { 0.4f, 0.4f, 0.4f };
		dino.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/joel.obj");

		auto luzTeste = m_ActiveScene->CreateEntity("LightTest");
		luzTeste.GetComponent<LE::TransformComponent>().Position = { 10.0f, 30.0f, -300.0f };
		luzTeste.AddComponent<LE::LightComponent>().Type = LE::LightType::Directional;

		// Teste de consumo de memória (Asset Cache)
		//for (int y = -720; y < 720; y += 300) {
		//	for (int x = -1280; x < 1280; x += 300) {
		//		auto dino = m_ActiveScene->CreateEntity("T-Rex " + std::to_string(x) + " , " + std::to_string(y));
		//		dino.GetComponent<LE::TransformComponent>().Scale = { 30.0f, 30.0f, 30.0f };
		//		dino.GetComponent<LE::TransformComponent>().Position = { x, y, 30.0f };
		//		dino.AddComponent<LE::MeshComponent>().ObjPath = "./Assets/joel.obj";
		//		dino.AddComponent<LE::MaterialComponent>().BaseColor = { 1.0f, 0.4f, 0.4f };
		//		dino.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/joel.obj");
		//	}
		//}

	}

	void OnUpdate(float ts) override {
		// App Iterate entra aqui
		// Renderer3D:
		LE::Renderer3D::BeginScene(m_Camera, m_BgColor);

		std::vector<LE::GPULight> frameLights;
		auto viewLights = m_ActiveScene->Reg().view<LE::TransformComponent, LE::LightComponent>();
		for (auto [entityID, transformComp, lightComp] : viewLights.each()) {
			LE::GPULight gpuLight;
			gpuLight.posAndType = glm::vec4(transformComp.Position, static_cast<float>(lightComp.Type));
			gpuLight.colorAndMaxDist = glm::vec4(lightComp.Color * lightComp.Intensity, lightComp.MaxDistance);
			frameLights.push_back(gpuLight);
		}
		LE::Renderer3D::SubmitLights(frameLights);

		auto view = m_ActiveScene->Reg().view<LE::MeshComponent, LE::TransformComponent, LE::MaterialComponent>();
		for (auto [entityID, meshComp, transComp, matComp] : view.each()) {
			if (!meshComp.Visible) { continue; }
			LE::Renderer3D::DrawMeshGPU(meshComp.RawMesh, transComp.GetTransform(), matComp);
		}

		LE::Renderer3D::EndScene();
	}

	virtual void OnImGuiRender() override {
		// ALWAYS FIRST!!!!!
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

		// aqui seria tudo do imgui (o render e tal)
		ImGui::Begin("Debug");

		// Exemplo rápido de botão pra testar criar novas entidades no Outliner
		if (ImGui::Button("Create Entity")) {
			m_SelectedEntity = m_ActiveScene->CreateEntity("New Entity");
			m_SelectedEntity.GetComponent<LE::TransformComponent>().Scale = { 1.0f, 1.0f, 1.0f };
			m_SelectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 10.0f };
			m_SelectedEntity.AddComponent<LE::MeshComponent>().ObjPath = "./Assets/joel.obj";
			m_SelectedEntity.AddComponent<LE::MaterialComponent>().BaseColor = { 0.8f, 0.2f, 0.2f };
			m_SelectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/joel.obj");
		}

		if (ImGui::DragFloat("OrthoSize", &m_Camera->GetOrthoSize())) {
			m_Camera->SetOrthoSize(m_Camera->GetOrthoSize());
		}
		glm::vec3 CamPos = m_Camera->GetPos();
		if (ImGui::DragFloat3("Camera Position", glm::value_ptr(CamPos), 1.0f)) {
			m_Camera->SetPos(CamPos);
		}

		ImGui::End();

		// desenha os paineis
		//m_ControlPanel.OnImGuiRender(m_ActiveScene, m_SelectedEntity, m_Camera);
		m_ControlPanel.OnImGuiRenderOutliner(m_ActiveScene.get(), m_SelectedEntity);
		m_ControlPanel.OnImGuiRenderCreateOpt(m_ActiveScene.get(), m_SelectedEntity);
		m_ControlPanel.OnImGuiRenderGameOpt();
		m_ControlPanel.OnImGuiRenderRendererOpt(m_Camera);

		// Inspector
		m_InspectorPanel.OnImGuiRender(m_SelectedEntity);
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

	// imgui panels
	ControlPanel m_ControlPanel;
	InspectorPanel m_InspectorPanel;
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