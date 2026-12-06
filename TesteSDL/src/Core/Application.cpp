#include "Application.h"
#include "Core/Log.h"
#include "Renderer/Renderer3D.h"
#include "Assets/AssetManager.h"

namespace LE {
	LeandroApplication* LeandroApplication::s_Instance = nullptr;

	LeandroApplication::LeandroApplication()
	{
		s_Instance = this;

		// Window
		m_Window = new Window();
		m_Window->Show();
		//m_Window = s_Editor->GetWindow();

		// renderer
		// context
		m_GraphicsContext = new GraphicsContext();
		if (!m_GraphicsContext->Init(m_Window)) {
			// ERROR
		}
		//m_GraphicsContext = s_Editor->GetContext();
		
		LE::Renderer3D::Init();

		// Initialize scripting
		ScriptEngine::Init();
		// Initilialize asset manager
		AssetManager::Init();

		m_ImGuiLayer = new ImGuiLayer();
		PushOverlay(m_ImGuiLayer);
		new_deltaTime = SDL_GetPerformanceCounter();
	}

	LeandroApplication::~LeandroApplication() {
		m_LayerStack.~LayerStack();

		AssetManager::Shutdown();
		Renderer3D::Shutdown();
		m_GraphicsContext->Shutdown();
		delete m_GraphicsContext;
		m_Window->Shutdown();
		delete m_Window;

		SDL_Quit();
	}

	//roda a cada frame
	void LeandroApplication::Run()
	{
		// TODO CALCULO DE DELTA TIME TEMPORARIO
		//Calc delta Time
		old_deltaTime = new_deltaTime;
		new_deltaTime = SDL_GetPerformanceCounter();
		deltaTime = (double)((new_deltaTime - old_deltaTime) / (double)SDL_GetPerformanceFrequency());

		
		if (!m_GraphicsContext->BeginFrame()) {
			LE_CORE_ERROR("COMMAND BUFFER ERROR");
			return;
		}

		for (LE::Layer* layer : m_LayerStack) {
			layer->OnUpdate(deltaTime); // TODO ARRUMAR AQUI PRO TIMESTEP
		}

		// ImGUI layer Update
		m_ImGuiLayer->Begin();
		for (Layer* layer : m_LayerStack) {
			layer->OnImGuiRender();
		}
		m_ImGuiLayer->End();

		// Window Update
		m_GraphicsContext->EndFrame();
	}

	void LeandroApplication::OnEvent(SDL_Event* event)
	{
		for (auto it = m_LayerStack.end(); it != m_LayerStack.begin();) {
			(*--it)->OnEvent(event);
			// TODO arrumar esse handled no futuro
			//if (event->handled) {
			//	break;
			//}
		}
	}

	void LeandroApplication::PushLayer(LE::Layer* layer) {
		m_LayerStack.PushLayer(layer);
		layer->OnAttatch();
	}

	void LeandroApplication::PushOverlay(LE::Layer* overlay) {
		m_LayerStack.PushOverlay(overlay);
		overlay->OnAttatch();
	}

}