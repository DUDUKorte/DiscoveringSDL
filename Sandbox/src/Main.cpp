#include <LeandroEditor.h>

class Sandbox : public LeandroApplication {
public:
	Sandbox() {

	}

	~Sandbox() override {

	}

	void OnStart() override {
		EditorApp::Get()->GetBGColor() = { 0.3f, 0.8f, 0.9f };
	}

	void OnEvent(SDL_Event* event) override {
		// manda o evento pra todas as layers

	}

	void OnTick(double deltaTime) override {
		// Atualiza todas as layers

	}

};

LeandroApplication* CreateApplication() {
	return new Sandbox();
}