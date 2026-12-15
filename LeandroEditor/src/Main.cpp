#include <LeandroEditor.h>
#include <imgui_impl_sdl3.h>
#include <imgui.h>
#include <ImGuizmo.h>

#include "ControlPanel.h"
#include "InspectorPanel.h"

class EditorLayer : public LE::Layer {
public:
	EditorLayer() : Layer("MainLayer") {
		// O INIT AQUI
		m_Camera = new Camera(0.1f, 100000.0f, 60.0f, LE::Renderer3D::UsePerspective);
		m_BgColor = { 0.2f, 0.2f, 0.2f };
		m_ActiveScene = std::make_unique<LE::Scene>();

		// SCRIPTS
		LE::ScriptEngine::SetActiveCamera(m_Camera);
		LE::ScriptEngine::SetBGColorPtr(&m_BgColor);
		//LE::ScriptEngine::SetRestartGameCallback();
	}

	void OnUpdate(float ts) override {
		// App Iterate entra aqui
		
		// MOUSE:
		if (m_RMBPressed) {
			// locka o mouse no centro da tela
			LockMouseToCenter();

			// Movimento da câmera
			glm::vec3 moveDir(0.0f);
			moveDir += m_Camera->Get_U() * static_cast<float>(LE::Input::IsKeyPressed(SDL_SCANCODE_D) - LE::Input::IsKeyPressed(SDL_SCANCODE_A));
			moveDir += m_Camera->Get_N() * static_cast<float>(LE::Input::IsKeyPressed(SDL_SCANCODE_W) - LE::Input::IsKeyPressed(SDL_SCANCODE_S));
			moveDir.y += static_cast<float>(LE::Input::IsKeyPressed(SDL_SCANCODE_Q) - LE::Input::IsKeyPressed(SDL_SCANCODE_E));
			m_Camera->SetPos(m_Camera->GetPos() + moveDir * m_CameraSpeed * ts);
		}

		// Renderer3D:
		LE::Renderer3D::BeginScene(m_Camera, m_BgColor);
		
		if (m_GameStarted) {
			m_ActiveScene->OnUpdateRuntime(ts);
		}
		else {
			m_ActiveScene->OnUpdateEditor(ts, m_Camera);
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
		if (ImGui::DragFloat3("Camera Position", glm::value_ptr(CamPos), 0.01f)) {
			m_Camera->SetPos(CamPos);
		}

		ImGui::End();

		// desenha os paineis
		//m_ControlPanel.OnImGuiRender(m_ActiveScene, m_SelectedEntity, m_Camera);
		m_ControlPanel.OnImGuiRenderOutliner(m_ActiveScene.get(), m_SelectedEntity);
		m_ControlPanel.OnImGuiRenderCreateOpt(m_ActiveScene.get(), m_SelectedEntity);
		if (m_ControlPanel.OnImGuiRenderGameOpt()) {
			OnBeginPlay();
		}
		m_ControlPanel.OnImGuiRenderRendererOpt(m_Camera);
		m_ControlPanel.OnImGuiRenderProjectOpt(m_ActiveScene.get());

		// Inspector
		m_InspectorPanel.OnImGuiRender(m_SelectedEntity);

		// Draw debug boxes do physics engine
		LE::PhysicsEngine::DrawDebugBoxes(m_ActiveScene.get(), m_Camera, LE::Renderer3D::UsePerspective);
		
		/// DRAW GIZMO
		if (m_Camera && !m_GameStarted && m_SelectedEntity && !m_RMBPressed) {
			ImGuizmo::SetOrthographic(!LE::Renderer3D::UsePerspective);

			ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());

			ImGuiViewport* mainViewport = ImGui::GetMainViewport();
			ImGuizmo::SetRect(mainViewport->Pos.x, mainViewport->Pos.y, mainViewport->Size.x, mainViewport->Size.y);

			// DESGAMBIARRADO: aogra pega matrizes do alvy ray em vez de calcular tudo sempre 
			const glm::mat4& viewMatrix = m_Camera->GetViewMatrix();
			const glm::mat4& projMatrix = m_Camera->GetProjectionMatrix();

			glm::mat4 modelMatrix;
			LE::TransformComponent& transComp = m_SelectedEntity.GetComponent<LE::TransformComponent>();
			ImGuizmo::RecomposeMatrixFromComponents(
				glm::value_ptr(transComp.Position),
				glm::value_ptr(transComp.Rotation),
				glm::value_ptr(transComp.Scale),
				glm::value_ptr(modelMatrix));

			ImGuizmo::Manipulate(
				glm::value_ptr(viewMatrix),
				glm::value_ptr(projMatrix),
				m_GuizmoOperation,
				m_GuizmoMode,
				glm::value_ptr(modelMatrix));

			if (ImGuizmo::IsUsing()) {
				if (LE::Input::IsKeyPressed(SDL_SCANCODE_LALT) && !m_AltDuplicated) {
					m_AltDuplicated = true;
					m_SelectedEntity = m_ActiveScene->CloneEntity({m_SelectedEntity, m_ActiveScene.get()});

					transComp = m_SelectedEntity.GetComponent<LE::TransformComponent>();
					ImGuizmo::RecomposeMatrixFromComponents(
						glm::value_ptr(transComp.Position),
						glm::value_ptr(transComp.Rotation),
						glm::value_ptr(transComp.Scale),
						glm::value_ptr(modelMatrix));

					ImGuizmo::Manipulate(
						glm::value_ptr(viewMatrix),
						glm::value_ptr(projMatrix),
						m_GuizmoOperation,
						m_GuizmoMode,
						glm::value_ptr(modelMatrix));
				}
				ImGuizmo::DecomposeMatrixToComponents(
					glm::value_ptr(modelMatrix),
					glm::value_ptr(transComp.Position),
					glm::value_ptr(transComp.Rotation),
					glm::value_ptr(transComp.Scale));
			}else {
				m_AltDuplicated = false;
			}
		}

		/// Desenhos in-Game
		if (m_GameStarted) {
			auto scrpView = m_ActiveScene->Reg().view<LE::ScriptComponent>();
			for (auto [entityID, scriptComp] : scrpView.each()) {
				LE::ScriptEngine::OnUI({ entityID, m_ActiveScene.get() });
			}
		}
	}

	void OnEvent(SDL_Event* event) override {

		// imgui lida primeiro com os eventos
		ImGui_ImplSDL3_ProcessEvent(event);

		// resto dos eventos


		// INPUT DO JOGO, TUDO ABAIXO É IGNORADO
		if (m_GameStarted) {
			if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_ESCAPE) {
				OnEndPlay();
			}

			auto scrpView = m_ActiveScene->Reg().view<LE::ScriptComponent>();
			for (auto [entityID, scriptComp] : scrpView.each()) {
				LE::ScriptEngine::OnInput({ entityID, m_ActiveScene.get() }, event);
			}
			return;
		}

		/// TECLAS
		if (event->type == SDL_EVENT_KEY_DOWN) {
			switch (event->key.key) {
			case SDLK_BACKSPACE:
				OnDeleteSelectedEntt();
				break;
			case SDLK_DELETE:
				OnDeleteSelectedEntt();
				break;
			case SDLK_Q:
				if (m_RMBPressed) break;
				m_GuizmoOperation = ImGuizmo::UNIVERSAL;
				break;
			case SDLK_W:
				if (m_RMBPressed) break;
				m_GuizmoOperation = ImGuizmo::TRANSLATE;
				break;
			case SDLK_E:
				if (m_RMBPressed) break;
				m_GuizmoOperation = ImGuizmo::ROTATE;
				break;
			case SDLK_R:
				if (m_RMBPressed) break;
				m_GuizmoOperation = ImGuizmo::SCALE;
				break;
			default:
				break;
			}
		}

		// MOUSE
		// esse é obrigatório antes de todos os eventos de mouse
		if (ImGui::GetIO().WantCaptureMouse) { return; }
		if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) { // BUTTON DOWN
			if (event->button.button == SDL_BUTTON_RIGHT) { // RMB
				OnRightMouseButtonPressed();
			}else if (event->button.button == SDL_BUTTON_LEFT) { // LMB
				SDL_MouseButtonEvent e = event->button;
				glm::vec3 rayOrigin(0.0f);
				glm::vec3 rayDirection(0.0f, 0.0f, 1.0f);

				if (m_Camera) {
					m_Camera->SRT_SRU(static_cast<float>(e.x), static_cast<float>(e.y), rayOrigin, rayDirection);
				}

				LE::RaycastHit hit = LE::PhysicsEngine::Raycast(m_ActiveScene.get(), rayOrigin, rayDirection, 100000.0f, entt::null, false, true);

				// Seleciona a mesh
				if (hit.outHit) {
					m_SelectedEntity = LE::Entity(hit.other, m_ActiveScene.get());
				}


				OnLeftMouseButtonPressed();
			}
		}else if (event->type == SDL_EVENT_MOUSE_BUTTON_UP) { // BUTTON UP
			if (event->button.button == SDL_BUTTON_RIGHT) { // RMB
				OnRightMouseButtonReleased();
			}else if (event->button.button == SDL_BUTTON_LEFT) { // LMB
				OnLeftMouseButtonReleased();
			}
		}

		else if (event->type == SDL_EVENT_MOUSE_MOTION) { // MOUSE MOTION
			if (m_RMBPressed) {
				glm::vec2 newRotation = m_Camera->GetRot() + glm::vec2(-event->motion.yrel * 0.1f, event->motion.xrel * 0.1f);
				m_Camera->SetRot(newRotation);
			}
		}
	}

private:
	void SetMouseHidden(bool hide) {
		LE::LeandroApplication::Get().GetWindow().SetRelativeMouseMode(hide);
	}

	void LockMouseToCenter() {
		LE::LeandroApplication::Get().GetWindow().WarpMouseToCenter();
	}

	void OnRightMouseButtonPressed(){
		SetMouseHidden(true);
		m_RMBPressed = true;
	}
	void OnRightMouseButtonReleased() {
		SetMouseHidden(false);
		m_RMBPressed = false;
	}

	void OnLeftMouseButtonPressed() {
		m_LMBPressed = true;
	}
	void OnLeftMouseButtonReleased() {
		m_LMBPressed = false;
	}

	void OnBeginPlay() {
		if (!m_GameStarted) {
			m_SelectedEntity = LE::Entity();
			m_PausedScene = LE::Scene::Copy(m_ActiveScene.get());
			std::swap(m_ActiveScene, m_PausedScene);
			m_GameStarted = true;

			// scripts
			LE::ScriptEngine::SetActiveScene(m_ActiveScene.get());
			//carregar os scripts de tds as entitys
			auto scrpView = m_ActiveScene->Reg().view<LE::ScriptComponent>();
			for (auto [entityID, scriptComp] : scrpView.each()) {
				LE::ScriptEngine::LoadEntityScript({ entityID, m_ActiveScene.get() }, scriptComp.ScriptPath);
				LE::ScriptEngine::OnBeginPlay({ entityID, m_ActiveScene.get() });
			}
		}
	}
	void OnEndPlay() {
		if (m_GameStarted) {
			m_SelectedEntity = LE::Entity();
			std::swap(m_ActiveScene, m_PausedScene);
			m_GameStarted = false;
			LE::ScriptEngine::ClearEnvironments();
			LE::ScriptEngine::SetActiveScene(m_ActiveScene.get());
		}
	}
	void OnGameRestart() {
		// aqui o jogo reiniciaria
	}

	void OnDeleteSelectedEntt() {
		if (m_SelectedEntity) {
			m_SelectedEntity.AddComponent<LE::DeleteEntt>();
			m_SelectedEntity = LE::Entity();
		}
	}
	void OnDeleteEntt(LE::Entity entity) {
		if (entity) {
			entity.AddComponent<LE::DeleteEntt>();
			if (m_SelectedEntity == entity) {
				m_SelectedEntity = LE::Entity();
			}
		}
	}

private:
	Camera* m_Camera = nullptr;
	std::unique_ptr<LE::Scene> m_ActiveScene;
	std::unique_ptr<LE::Scene> m_PausedScene;
	LE::Entity m_SelectedEntity;
	glm::vec3 m_BgColor = { 0.2f, 0.2f, 0.2f };
	bool m_GameStarted = false;

	// imgui panels
	ControlPanel m_ControlPanel;
	InspectorPanel m_InspectorPanel;
	ImGuizmo::OPERATION m_GuizmoOperation = ImGuizmo::TRANSLATE;
	ImGuizmo::MODE m_GuizmoMode = ImGuizmo::LOCAL;
	bool m_AltDuplicated = false;

	// Controls
	bool m_RMBPressed = false;
	bool m_LMBPressed = false;
	float m_CameraSpeed = 1.0f;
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