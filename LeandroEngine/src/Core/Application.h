#pragma once
#include "LayerStack.h"
#include "Core/ImGuiLayer.h"

#include "Platform/Window.h"
#include "Renderer/GraphicsContext.h"

// roubei da minha IC
namespace LE {
	class LeandroApplication {
	public:
		LeandroApplication();
		virtual ~LeandroApplication();

		void Run();
		virtual void OnEvent(SDL_Event* event);

		void PushLayer(LE::Layer* layer);
		void PushOverlay(LE::Layer* overlay);

		virtual void OnTick(double deltaTime) {};

		static inline LeandroApplication& Get() { return *s_Instance; }

		inline Window& GetWindow() const { return *m_Window; }
		inline GraphicsContext& GetContext() const { return *m_GraphicsContext; }

	private:
		Window* m_Window = nullptr;
		GraphicsContext* m_GraphicsContext = nullptr;
		ImGuiLayer* m_ImGuiLayer;

		LayerStack m_LayerStack;

		bool m_Running = true;
		float m_LastFrameTime = 0.0f;

		float deltaTime = 0.0f;
		float old_deltaTime = 0.0f, new_deltaTime = 0.0f;

		static LeandroApplication* s_Instance;
	};

	LeandroApplication* CreateApplication();
}