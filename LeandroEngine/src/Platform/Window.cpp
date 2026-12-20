#include "Window.h"

#include <Core/Log.h>
#include <SDL3/SDL.h>
#include <Renderer/GraphicsContext.h>

LE::Window::Window(const WindowProperties& props /*= WindowProperties()*/) : m_WindowProperties(props)
{
	/*IMGUI FUNCIONA PFV*/
	LE_CORE_TRACE("Initializing Window");
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO))
	{
		printf("Error: SDL_Init(): %s\n", SDL_GetError());
	}

	// Create window with SDL_Renderer graphics context
	float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
	SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;

	LE_CORE_TRACE("Creating SDL Window...");
	m_Window = SDL_CreateWindow(m_WindowProperties.Title.c_str(), static_cast<int>(m_WindowProperties.Width) * main_scale, static_cast<int>(m_WindowProperties.Height) * main_scale, window_flags);
	if (m_Window == nullptr)
	{
		printf("Error: SDL_CreateWindow(): %s\n", SDL_GetError());
	}
}

void LE::Window::Shutdown()
{
	SDL_DestroyWindow((SDL_Window*)m_Window);
}

void LE::Window::Show()
{
	SDL_SetWindowPosition(static_cast<SDL_Window*>(m_Window), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	SDL_ShowWindow(static_cast<SDL_Window*>(m_Window));
}

void LE::Window::UpdateSize()
{
	SDL_GetWindowSizeInPixels((SDL_Window*)m_Window, &m_WindowProperties.Width, &m_WindowProperties.Height);
}

void LE::Window::SetRelativeMouseMode(bool enabled)
{
	SDL_SetWindowRelativeMouseMode((SDL_Window*)m_Window, enabled);
}

void LE::Window::WarpMouseToCenter()
{
	SDL_WarpMouseInWindow((SDL_Window*)m_Window, m_WindowProperties.Width / 2.0f, m_WindowProperties.Height / 2.0f);
}