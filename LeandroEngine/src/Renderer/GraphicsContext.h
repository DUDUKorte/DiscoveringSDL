#pragma once

struct SDL_GPUDevice;
struct SDL_GPUCommandBuffer;
struct SDL_GPUTexture;

namespace LE {

	class Window;

	class GraphicsContext {
	public:
		GraphicsContext() = default;
		~GraphicsContext() = default;

		bool Init(Window* window);
		void Shutdown();

		// false se minimizada
		bool BeginFrame();
		void EndFrame();

		inline SDL_GPUDevice* GetDevice() const { return m_Device; }
		inline SDL_GPUCommandBuffer* GetCommandBuffer() const { return m_CommandBuffer; }
		inline SDL_GPUTexture* GetSwapchainTexture() const { return m_SwapchainTexture; }
		inline Window* GetWindow() const { return m_Window; }

	private:
		Window* m_Window = nullptr;
		SDL_GPUDevice* m_Device = nullptr;
		SDL_GPUCommandBuffer* m_CommandBuffer = nullptr;
		SDL_GPUTexture* m_SwapchainTexture = nullptr;
	};

}
