#include <LeandroEditor.h>
#include <imgui_impl_sdl3.h>
#include <imgui.h>

class EditorLayer : public LE::Layer {
public:
	EditorLayer() : Layer("MainLayer") {
		// O INIT AQUI
		m_Camera = new Camera(0.1f, 100000.0f, 60.0f, LE::Renderer3D::UsePerspective);
		m_BgColor = { 0.2f, 0.2f, 0.2f };
	}

	void OnUpdate(float ts) override {
		// App Iterate entra aqui
		// Renderer3D:
		LE::Renderer3D::BeginScene(m_Camera, m_BgColor);


		LE::Renderer3D::EndScene();
	}

	virtual void OnImGuiRender() override {
		// aqui seria tudo do imgui (o render e tal)
		ImGui::Begin("Window Test");
		ImGui::Text("Some text");
		ImGui::Button("button");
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