#pragma once
#include <string>

namespace LE {
	typedef struct WindowProperties {
		std::string Title = "LeandroEditor";
		int Width = 1280;
		int Height = 720;
	} WindowProperties;
	
	class GPUDevice;
	class Window {
	public:
		Window(const WindowProperties& props = WindowProperties());
		~Window() = default;

		int Init();
		void Shutdown();
		void Show();

		// TODO: Remover quando criar ImGUILayer separado
		void InitImGui(GPUDevice* gpuDevice);
		void ShutdownImGui();
	
		void UpdateSize();
		void SetRelativeMouseMode(bool enabled);
		void WarpMouseToCenter();

		inline int GetWidth() const { return m_WindowProperties.Width; }
		inline int GetHeight() const { return m_WindowProperties.Height; }
		inline void* GetBackendWindow() const { return m_Window; }
		inline WindowProperties& GetWindowProperties() { return m_WindowProperties; }

		// TODO: Remover quado criar o FileDialogs
		static std::string OpenObjFileDialog();
		static std::string OpenLuaFileDialog();
		static std::string OpenSaveProjectDialog();
		static std::string OpenLoadProjectDialog();

	private:
		void SetupCustomEditorStyle(float main_scale);
	
	private:
		WindowProperties m_WindowProperties = {};
		void* m_Window = nullptr;
	};
}
