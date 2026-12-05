#include "Window.h"

#include <Core/Log.h>
#include <SDL3/SDL.h>
#include <Renderer/GraphicsContext.h>

#include <imgui.h>
#include <ImGuizmo.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>

int LE::Window::Init()
{
	/*IMGUI FUNCIONA PFV*/
	LE_CORE_TRACE("Initializing Window");
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO))
	{
		printf("Error: SDL_Init(): %s\n", SDL_GetError());
		return 0;
	}

	// Create window with SDL_Renderer graphics context
	float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
	SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;

	LE_CORE_TRACE("Creating SDL Window...");
	m_Window = SDL_CreateWindow(m_WindowProperties.Title.c_str(), static_cast<int>(m_WindowProperties.Width) * main_scale, static_cast<int>(m_WindowProperties.Height) * main_scale, window_flags);
	if (m_Window == nullptr)
	{
		printf("Error: SDL_CreateWindow(): %s\n", SDL_GetError());
		return 0;
	}

	return 1;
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

void LE::Window::InitImGui(GraphicsContext* context)
{
	float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
	
	LE_CORE_TRACE("Setting up Dear ImGui context...");
	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

	//style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
	//style.FontScaleDpi = main_scale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)

	// Setup Dear ImGui style
	SetupCustomEditorStyle(main_scale);
	io.Fonts->AddFontFromFileTTF("./Assets/fonts/RobotoMono-Bold.ttf", 16.0f);

	// Setup Platform/Renderer backends
	ImGui_ImplSDL3_InitForSDLGPU(static_cast<SDL_Window*>(m_Window));
	ImGui_ImplSDLGPU3_InitInfo init_info = {};
	init_info.Device = context->GetDevice();
	init_info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(context->GetDevice(), static_cast<SDL_Window*>(m_Window));
	init_info.MSAASamples = SDL_GPU_SAMPLECOUNT_1;                      // Only used in multi-viewports mode.
	init_info.SwapchainComposition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;  // Only used in multi-viewports mode.
	init_info.PresentMode = SDL_GPU_PRESENTMODE_VSYNC;
	ImGui_ImplSDLGPU3_Init(&init_info);

	ImGuizmo::Style& gizmoStyle = ImGuizmo::GetStyle();

	//// 1. Espessuras e tamanhos (em pixels)
	gizmoStyle.TranslationLineThickness = 4.0f; // Grossura das linhas de mover
	gizmoStyle.TranslationLineArrowSize = 7.0f; // Tamanho da ponta da seta
	gizmoStyle.RotationLineThickness = 3.0f; // Grossura do anel de rotação
	gizmoStyle.RotationOuterLineThickness = 4.0f; // Grossura do anel externo de rotação
	gizmoStyle.ScaleLineThickness = 4.0f; // Grossura das linhas de escala
	gizmoStyle.ScaleLineCircleSize = 7.0f; // Tamanho do quadradinho/bolinha na ponta da escala
	gizmoStyle.CenterCircleSize = 6.0f; // Tamanho do círculo central
	
	LE_CORE_TRACE("Updating Window size...");
	SDL_GetWindowSizeInPixels(static_cast<SDL_Window*>(m_Window), &m_WindowProperties.Width, &m_WindowProperties.Height);
	LE_CORE_TRACE("WIDTH: " + std::to_string(m_WindowProperties.Width) + " | HEIGHT: " + std::to_string(m_WindowProperties.Height));
}

void LE::Window::ShutdownImGui()
{
	// [If using SDL_MAIN_USE_CALLBACKS: all code below would likely be your SDL_AppQuit() function]
	ImGui_ImplSDLGPU3_Shutdown();
	//ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
}

bool LE::Window::BeginImGui()
{
	/* IMGUI */
	if (SDL_GetWindowFlags((SDL_Window*)m_Window) & SDL_WINDOW_MINIMIZED)
	{
		SDL_Delay(10);
		return false;
	}

	// Start the Dear ImGui frame
	ImGuiIO& io = ImGui::GetIO();
	ImGui_ImplSDLGPU3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
	ImGuizmo::BeginFrame();
	
	return true;
}

void LE::Window::EndImGui(GraphicsContext* context)
{
	ImGuiIO& io = ImGui::GetIO();

	// último render pass pra desenhar a imgui por cima
	ImGui_ImplSDLGPU3_PrepareDrawData(ImGui::GetDrawData(), context->GetCommandBuffer());
	SDL_GPUColorTargetInfo colorTargInfo = {};
	colorTargInfo.texture = context->GetSwapchainTexture();
	colorTargInfo.load_op = SDL_GPU_LOADOP_LOAD; // deixa esse como LAOD, se colcoar CLEAR ele vai apagar o fundo pra desenhar o ImGui
	colorTargInfo.store_op = SDL_GPU_STOREOP_STORE;

	// renderiza o imgui por cima de tudo
	SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(context->GetCommandBuffer(), &colorTargInfo, 1, nullptr);
	ImGui_ImplSDLGPU3_RenderDrawData(ImGui::GetDrawData(), context->GetCommandBuffer(), renderPass);
	SDL_EndGPURenderPass(renderPass);

	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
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

void LE::Window::SetupCustomEditorStyle(float main_scale) {
	ImGuiStyle& style = ImGui::GetStyle();
	ImGuiIO& io = ImGui::GetIO();

	// 1. Paddings e Espaçamentos (10 e 5)
	style.WindowPadding = ImVec2(10.0f, 10.0f);
	style.FramePadding = ImVec2(10.0f, 5.0f);
	style.ItemSpacing = ImVec2(10.0f, 5.0f);
	style.ItemInnerSpacing = ImVec2(5.0f, 5.0f);
	style.IndentSpacing = 10.0f;
	style.GrabMinSize = 14.0f;
	style.ScrollbarSize = 10.0f;

	// 2. Bordas e Arredondamentos (4 e 2)
	style.WindowBorderSize = 0.0f;
	style.ChildBorderSize = 2.0f;
	style.PopupBorderSize = 0.0f;
	style.FrameBorderSize = 1.0f;
	style.TabBorderSize = 0.0f;

	style.WindowRounding = 5.0f;
	style.ChildRounding = 4.0f;
	style.FrameRounding = 2.0f;
	style.PopupRounding = 2.0f;
	style.ScrollbarRounding = 2.0f;
	style.GrabRounding = 2.0f;
	style.TabRounding = 2.0f;

	style.ScrollbarSize = 10.0f;
	style.ScrollbarPadding = 4.0f;

	style.TabBarBorderSize = 0.0f;
	style.TabBarOverlineSize = 0.0f;

	style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
	style.WindowBorderHoverPadding = 7.0f;
	style.WindowMenuButtonPosition = ImGuiDir_Right;
	style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
	style.SeparatorSize = 5.0f;
	style.SeparatorTextBorderSize = 5.0f;
	style.SeparatorTextAlign = ImVec2(0.5f, 0.5f);
	style.DockingSeparatorSize = 0.0f;

	// 3. Paleta de Cores extraída direto da sua print
	ImVec4* colors = style.Colors;

	// Fundos principais (Cinza-ardósia escuro: ~34, 42, 45)
	colors[ImGuiCol_WindowBg] = ImVec4(0.13f, 0.16f, 0.18f, 0.6f);
	colors[ImGuiCol_ChildBg] = ImVec4(0.13f, 0.16f, 0.18f, 0.7f);
	colors[ImGuiCol_PopupBg] = ImVec4(0.11f, 0.13f, 0.15f, 0.6f);

	// Bordas e Separadores (~80, 82, 87)
	colors[ImGuiCol_Border] = ImVec4(0.31f, 0.32f, 0.34f, 0.65f);
	colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	colors[ImGuiCol_Separator] = ImVec4(0.31f, 0.32f, 0.34f, 0.65f);
	colors[ImGuiCol_SeparatorHovered] = ImVec4(0.24f, 0.41f, 0.59f, 0.78f);
	colors[ImGuiCol_SeparatorActive] = ImVec4(0.24f, 0.41f, 0.59f, 1.00f);

	// Inputs, DragFloats e Checkboxes (Quase preto azulado: ~17, 22, 26)
	colors[ImGuiCol_FrameBg] = ImVec4(0.07f, 0.09f, 0.10f, 0.8f);
	colors[ImGuiCol_FrameBgHovered] = ImVec4(0.12f, 0.15f, 0.18f, 0.9f);
	colors[ImGuiCol_FrameBgActive] = ImVec4(0.16f, 0.21f, 0.25f, 0.9f);

	// Barra de Título das Janelas / Dock (~22, 39, 60)
	colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.15f, 0.24f, 1.00f);
	colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.22f, 0.35f, 1.00f);
	colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.09f, 0.15f, 0.24f, 0.75f);

	// Botões, Headers ("Transform") e Seleções (Azul ~60, 105, 150)
	colors[ImGuiCol_Button] = ImVec4(0.24f, 0.41f, 0.59f, 1.00f);
	colors[ImGuiCol_ButtonHovered] = ImVec4(0.29f, 0.51f, 0.75f, 1.00f);
	colors[ImGuiCol_ButtonActive] = ImVec4(0.18f, 0.35f, 0.53f, 1.00f);

	colors[ImGuiCol_Header] = ImVec4(0.20f, 0.34f, 0.49f, 1.00f);
	colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.45f, 0.65f, 1.00f);
	colors[ImGuiCol_HeaderActive] = ImVec4(0.29f, 0.51f, 0.75f, 1.00f);

	// Abas do Docking ("Control pannel", "Inspector")
	colors[ImGuiCol_Tab] = ImVec4(0.14f, 0.24f, 0.36f, 1.00f);
	colors[ImGuiCol_TabHovered] = ImVec4(0.29f, 0.51f, 0.75f, 1.00f);
	colors[ImGuiCol_TabSelected] = ImVec4(0.25f, 0.46f, 0.70f, 1.00f);
	colors[ImGuiCol_TabDimmed] = ImVec4(0.09f, 0.15f, 0.24f, 1.00f);
	colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.18f, 0.32f, 0.48f, 1.00f);

	// Checkmark, Sliders e Destaques (Azul vivo ~58, 128, 224)
	colors[ImGuiCol_CheckMark] = ImVec4(0.23f, 0.50f, 0.88f, 1.00f);
	colors[ImGuiCol_SliderGrab] = ImVec4(0.24f, 0.45f, 0.68f, 1.00f);
	colors[ImGuiCol_SliderGrabActive] = ImVec4(0.29f, 0.55f, 0.85f, 1.00f);
	colors[ImGuiCol_DockingPreview] = ImVec4(0.24f, 0.45f, 0.68f, 0.70f);

	// Ajuste para Multi-Viewports (mantém cantos retos quando a janela sai do app)
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		style.WindowRounding = 0.0f;
		style.Colors[ImGuiCol_WindowBg].w = 0.6f;
	}

	// Aplica o DPI scale por cima dos tamanhos configurados
	style.ScaleAllSizes(main_scale);
	style.FontScaleDpi = main_scale;
}



