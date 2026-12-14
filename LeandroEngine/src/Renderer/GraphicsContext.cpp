#include "GraphicsContext.h"
#include <Core/Log.h>
#include <SDL3/SDL.h>
#include <Platform/Window.h>
#include <imgui.h>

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
	
	return true;
}

void LE::GraphicsContext::Shutdown()
{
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
	m_CommandBuffer = nullptr;
	m_SwapchainTexture = nullptr;

	ImGuiIO& io = ImGui::GetIO();
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
}

