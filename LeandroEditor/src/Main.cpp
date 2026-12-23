#include <LeandroEngine.h>
#include <imgui_impl_sdl3.h>
#include <imgui.h>
#include <ImGuizmo.h>

#include "ControlPanel.h"
#include "InspectorPanel.h"

class EditorLayer : public LE::Layer {
public:
	EditorLayer() : Layer("MainLayer") {
		//criar o frame buffer da viewport
		LE::FrameBufferSpecification frameBufSpec = {};
		frameBufSpec.width = LE::LeandroApplication::Get().GetWindow().GetWidth();
		frameBufSpec.height = LE::LeandroApplication::Get().GetWindow().GetHeight();
		frameBufSpec.ColorFormats = { SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM };
		frameBufSpec.DepthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
		m_ViewportFB = new LE::FrameBuffer(frameBufSpec);
		m_ViewportSize.x = m_ViewportFB->GetWidth();
		m_ViewportSize.y = m_ViewportFB->GetHeight();

		// O INIT AQUI
		m_Camera = new LE::Camera(0.1f, 100000.0f, 60.0f, LE::Renderer3D::UsePerspective, m_ViewportSize);
		m_BgColor = { 0.42f, 1.0f, 0.98f };
		m_ActiveScene = std::make_unique<LE::Scene>();

		// SCRIPTS
		LE::ScriptEngine::SetActiveCamera(m_Camera);
		LE::ScriptEngine::SetBGColorPtr(&m_BgColor);
		LE::ScriptEngine::SetRestartGameCallback([this]() { OnGameRestart(); });

		m_ControlPanel.SetBeginPlayCallback([this]() {OnBeginPlay(); });
	}

	void OnUpdate(float deltaTime) override {
		// App Iterate entra aqui
		
		// MOUSE:
		if (m_RMBPressed) {
			// locka o mouse no centro da tela
			LockMouseToCenter();

			// Movimento da câmera
			glm::vec3 moveDir(0.0f);
			moveDir += m_Camera->GetRight() * static_cast<float>(LE::Input::IsKeyPressed(SDL_SCANCODE_D) - LE::Input::IsKeyPressed(SDL_SCANCODE_A));
			moveDir += m_Camera->GetForward() * static_cast<float>(LE::Input::IsKeyPressed(SDL_SCANCODE_W) - LE::Input::IsKeyPressed(SDL_SCANCODE_S));
			moveDir.y += static_cast<float>(LE::Input::IsKeyPressed(SDL_SCANCODE_E) - LE::Input::IsKeyPressed(SDL_SCANCODE_Q));
			m_Camera->SetPos(m_Camera->GetPos() + moveDir * m_CameraSpeed * deltaTime);
		}

		// atualiza o tamanho do frame buffer se necessario
		glm::vec2 viewportSize = { m_ViewportFB->GetWidth(), m_ViewportFB->GetHeight() };
		if (viewportSize != m_ViewportSize) {
			m_ViewportFB->Resize(m_ViewportSize.x, m_ViewportSize.y);
			m_Camera->OnResize(m_ViewportSize);
		}


		// Physics, movement, scripts, etc...
		if (m_GameStarted) {
			m_ActiveScene->OnUpdateRuntime(deltaTime);
		}
		else {
			m_ActiveScene->OnUpdateEditor(deltaTime, m_Camera);
		}

		// Renderer3D:
		LE::Renderer3D::BeginScene(m_Camera, m_BgColor, m_ViewportFB);
		m_ActiveScene->OnRender(m_Camera);
		LE::Renderer3D::EndScene();
	}

	virtual void OnImGuiRender() override {
		// ALWAYS FIRST!!!!!
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		//ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

		static bool dockspaceOpen = true;
		static bool opt_fullscreen_persistent = true;
		bool opt_fullscreen = opt_fullscreen_persistent;
		static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;

		ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
		if (opt_fullscreen) {
			ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImGui::SetNextWindowPos(viewport->Pos);
			ImGui::SetNextWindowSize(viewport->Size);
			ImGui::SetNextWindowViewport(viewport->ID);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
			window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
		}

		if (dockspace_flags & ImGuiDockNodeFlags_PassthruCentralNode) {
			window_flags |= ImGuiWindowFlags_NoBackground;
		}

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::Begin("Dockspace Demo", &dockspaceOpen, window_flags);
		ImGui::PopStyleVar();

		if (opt_fullscreen) {
			ImGui::PopStyleVar(2);
		}

		if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable) {
			ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
			ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);
		}

		m_ControlPanel.OnImGuiRenderMainMenuBar(m_ActiveScene.get(), m_SelectedEntity);
		
		/// VIEWPORT
		ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_MenuBar);
		m_ControlPanel.OnImGuiRenderViewportMenuBar(m_GuizmoOperation, m_GuizmoMode, m_Camera);
		
		ImVec2 avail = ImGui::GetContentRegionAvail();
		m_ViewportSize = { glm::max(avail.x, 10.0f), glm::max(avail.y, 10.0f) };
		ImGui::Image((ImTextureID)m_ViewportFB->GetColorAttachment(0), avail);

		/// DRAW GuIZMO
		if (m_Camera && !m_GameStarted && m_SelectedEntity && !m_RMBPressed) {
			m_ControlPanel.OnImGuiRenderGuizmo(m_ActiveScene.get(), m_SelectedEntity, m_Camera, m_GuizmoOperation, m_GuizmoMode);
		}

		m_ViewportBoundsMin = { ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y };
		m_ViewportFocused = ImGui::IsWindowFocused();
		m_ViewportHovered = ImGui::IsWindowHovered();

		ImGui::End();

		// aqui seria tudo do imgui (o render e tal)
		ImGui::Begin("Debug");
		if (ImGui::DragFloat("OrthoSize", &m_Camera->GetOrthoSize(), 0.01f, 0.1f)) {
			m_Camera->SetOrthoSize(m_Camera->GetOrthoSize());
		}
		glm::vec3 CamPos = m_Camera->GetPos();
		if (ImGui::DragFloat3("Camera Position", glm::value_ptr(CamPos), 0.01f)) {
			m_Camera->SetPos(CamPos);
		}
		ImGui::End();

		// desenha os paineis

		// Control panel
		m_ControlPanel.OnImGuiRender(m_ActiveScene.get(), m_SelectedEntity, m_Camera, m_GuizmoOperation, m_GuizmoMode, m_BgColor);
		// Inspector
		m_InspectorPanel.OnImGuiRender(m_SelectedEntity);

		/// Desenhos in-Game
		if (m_GameStarted) {
			auto scrpView = m_ActiveScene->Reg().view<LE::ScriptComponent>();
			for (auto [entityID, scriptComp] : scrpView.each()) {
				LE::ScriptEngine::OnUI({ entityID, m_ActiveScene.get() });
			}
		}

		ImGui::End();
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
				if (scriptComp.InputEnabled) {
					LE::ScriptEngine::OnInput({ entityID, m_ActiveScene.get() }, event);
				}
			}
			return;
		}

		// TODO: STATE MACHINE PRA DIFERENTES ESQUEMAS DE COMANDOS NO EDITOR
		/// TECLAS
		if (event->type == SDL_EVENT_KEY_DOWN) {
			if (ImGuizmo::IsUsing() || ImGui::GetIO().WantTextInput) { return; }
			switch (event->key.key) {
			case SDLK_BACKSPACE:
				OnDeleteSelectedEntt();
				break;
			case SDLK_DELETE:
				OnDeleteSelectedEntt();
				break;
			case SDLK_Q:
				if (m_RMBPressed) break;
				m_GuizmoOperation = GuizmoOperation::None;
				break;
			case SDLK_W:
				if (m_RMBPressed) break;
				m_GuizmoOperation = GuizmoOperation::Translate;
				break;
			case SDLK_E:
				if (m_RMBPressed) break;
				m_GuizmoOperation = GuizmoOperation::Rotate;
				break;
			case SDLK_R:
				if (m_RMBPressed) break;
				m_GuizmoOperation = GuizmoOperation::Scale;
				break;
			default:
				break;
			}
		}

		// MOUSE
		// esse é obrigatório antes de todos os eventos de mouse
		if (ImGui::GetIO().WantCaptureMouse && !m_ViewportHovered) { return; }
		if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) { // BUTTON DOWN
			if (event->button.button == SDL_BUTTON_RIGHT) { // RMB
				OnRightMouseButtonPressed();
			}else if (event->button.button == SDL_BUTTON_LEFT) { // LMB
				if (ImGuizmo::IsUsing() || ImGuizmo::IsOver()) { return; }
				SDL_MouseButtonEvent e = event->button;
				glm::vec3 rayOrigin(0.0f);
				glm::vec3 rayDirection(0.0f, 0.0f, 1.0f);

				if (m_Camera) {
					m_Camera->SRT_SRU(static_cast<float>(e.x) - m_ViewportBoundsMin.x, static_cast<float>(e.y) - m_ViewportBoundsMin.y, rayOrigin, rayDirection);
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
				glm::vec2 newRotation = m_Camera->GetRot() - glm::vec2(event->motion.yrel * 0.1f, event->motion.xrel * 0.1f);
				m_Camera->SetRot(newRotation);
			}
		}

		else if (event->type == SDL_EVENT_MOUSE_WHEEL) { // MOUSE WHEEL
			SDL_MouseWheelEvent e = event->wheel;
			if (m_RMBPressed) {
				if (m_Camera->IsPerspective()) {
					m_CameraSpeed += 0.1f * e.y;
					m_CameraSpeed = glm::clamp(m_CameraSpeed, 0.1f, 100.0f);
				}
				else {
					m_Camera->SetOrthoSize(m_Camera->GetOrthoSize() - (0.05f * e.y));
				}
			}
		}
	}

	void OnGameRestart() {
		// aqui o jogo reiniciaria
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
			m_ActiveScene->OnRuntimeStop();

			m_PausedScene = LE::Scene::Copy(m_ActiveScene.get());
			std::swap(m_ActiveScene, m_PausedScene);
			
			m_ActiveScene->OnRuntimeStart();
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
			m_ActiveScene->OnRuntimeStop();
			m_SelectedEntity = LE::Entity();

			std::swap(m_ActiveScene, m_PausedScene);
			m_GameStarted = false;
			//m_ActiveScene->OnRuntimeStart(); // aqui ele reinicia os objetos de física na cena do editor pra desenhar os debugs
			
			LE::ScriptEngine::ClearEnvironments();
			LE::ScriptEngine::SetActiveScene(m_ActiveScene.get());
		}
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
	LE::Camera* m_Camera = nullptr;
	std::unique_ptr<LE::Scene> m_ActiveScene;
	std::unique_ptr<LE::Scene> m_PausedScene;
	LE::Entity m_SelectedEntity;
	glm::vec3 m_BgColor = { 0.2f, 0.2f, 0.2f };
	bool m_GameStarted = false;

	// VIEWPORT
	LE::FrameBuffer* m_ViewportFB = nullptr;
	glm::vec2 m_ViewportSize = {}; // x = width ; y = height
	bool m_ViewportFocused = false;
	bool m_ViewportHovered = false;
	glm::vec2 m_ViewportBoundsMin = { 0.0f, 0.0f };

	// imgui panels
	ControlPanel m_ControlPanel;
	InspectorPanel m_InspectorPanel;
	GuizmoOperation m_GuizmoOperation = GuizmoOperation::None;
	GuizmoMode m_GuizmoMode = GuizmoMode::Global;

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