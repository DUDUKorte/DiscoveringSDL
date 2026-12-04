#include "GraphicsContext.h"
#include <Core/Log.h>
#include <SDL3/SDL.h>
#include <Platform/Window.h>

bool LE::GraphicsContext::Init(Window* window)
{
	m_Window = window;
	LE_CORE_TRACE("Creating SDL Renderer...");
	m_Device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL, false, "vulkan");
	if (!m_Device) {
		SDL_Log("Error: SDL_CreateGPUDevice(): %s\n", SDL_GetError());
		return false;
	}

	if (!SDL_ClaimWindowForGPUDevice(m_Device, (SDL_Window*)m_Window->GetBackendWindow())) {
		SDL_Log("Error: SDL_ClaimWindowForGPUDevice(): %s\n", SDL_GetError());
		return false;
	}

	SDL_SetGPUSwapchainParameters(m_Device, (SDL_Window*)m_Window->GetBackendWindow(), SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_IMMEDIATE);
	
	
	// Inicializa o buffer
	SDL_GPUTextureCreateInfo textInfo = {};
	textInfo.height = m_Window->GetHeight();
	textInfo.width = m_Window->GetWidth();
	textInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	textInfo.type = SDL_GPU_TEXTURETYPE_2D;
	textInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
	textInfo.layer_count_or_depth = 1;
	textInfo.num_levels = 1;
	m_SwapchainTexture = SDL_CreateGPUTexture(m_Device, &textInfo);
	
	return true;
}

void LE::GraphicsContext::Shutdown()
{
	if (m_SwapchainTexture) {
		SDL_ReleaseGPUTexture(m_Device, m_SwapchainTexture);
	}
	//SDL_DestroyRenderer(m_WindowProperties.Renderer);
	SDL_ReleaseWindowFromGPUDevice(m_Device, (SDL_Window*)m_Window->GetBackendWindow());
	SDL_DestroyGPUDevice(m_Device);
}

bool LE::GraphicsContext::BeginFrame()
{
	// isso aqui é bascimanete como se fosse o ImGui NewFrame, mas aseria tipo o Renderer3D::NewFrame()
	// mas sme fazer essa função NewFrame()
	m_CommandBuffer = SDL_AcquireGPUCommandBuffer(m_Device);
	SDL_WaitAndAcquireGPUSwapchainTexture(m_CommandBuffer, (SDL_Window*)m_Window->GetBackendWindow(), &m_SwapchainTexture, nullptr, nullptr);

	// se tiver minimizada (ou só dar erro aklsdhjksdfjgh)
	if (m_SwapchainTexture == nullptr) {
		SDL_SubmitGPUCommandBuffer(m_CommandBuffer);
		return false;
	}

	return true;
}

void LE::GraphicsContext::EndFrame()
{
	// Manda a GPU executar tudo
	SDL_SubmitGPUCommandBuffer(m_CommandBuffer);
}

