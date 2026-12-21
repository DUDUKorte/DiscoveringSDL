#include "ImGuiLayer.h"

#include <imgui.h>
#include <ImGuizmo.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>

#include "Core/Application.h"
#include "Core/Log.h"

namespace LE {

    ImGuiLayer::ImGuiLayer() : Layer("") {}

    ImGuiLayer::~ImGuiLayer() {}

    void ImGuiLayer::OnAttatch() {
		float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());

		//LE_CORE_TRACE("Setting up Dear ImGui context...");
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

		LeandroApplication& app = LeandroApplication::Get();
		SDL_Window* window = static_cast<SDL_Window*>(app.GetWindow().GetBackendWindow());
        GraphicsContext context = app.GetContext();

		// Setup Platform/Renderer backends
		ImGui_ImplSDL3_InitForSDLGPU(window);
		ImGui_ImplSDLGPU3_InitInfo init_info = {};
		init_info.Device = context.GetDevice();
		init_info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(context.GetDevice(), window);
		init_info.MSAASamples = SDL_GPU_SAMPLECOUNT_1;                      // Only used in multi-viewports mode.
		init_info.SwapchainComposition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;  // Only used in multi-viewports mode.
		init_info.PresentMode = SDL_GPU_PRESENTMODE_IMMEDIATE;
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
    }

    void ImGuiLayer::OnDetach() {
		// [If using SDL_MAIN_USE_CALLBACKS: all code below would likely be your SDL_AppQuit() function]
		ImGui_ImplSDLGPU3_Shutdown();
		//ImGui_ImplSDLRenderer3_Shutdown();
		ImGui_ImplSDL3_Shutdown();
		ImGui::DestroyContext();
    }


    void ImGuiLayer::Begin() {
		// Start the Dear ImGui frame
		ImGuiIO& io = ImGui::GetIO();
		ImGui_ImplSDLGPU3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();
		ImGuizmo::BeginFrame();
    }

    void ImGuiLayer::End() {
		ImGuiIO& io = ImGui::GetIO();
		GraphicsContext context = LeandroApplication::Get().GetContext();

		ImGui::Render();

		// último render pass pra desenhar a imgui por cima
		ImGui_ImplSDLGPU3_PrepareDrawData(ImGui::GetDrawData(), context.GetCommandBuffer());
		SDL_GPUColorTargetInfo colorTargInfo = {};
		colorTargInfo.texture = context.GetSwapchainTexture();
		colorTargInfo.load_op = SDL_GPU_LOADOP_CLEAR; // deixa esse como LAOD, se colcoar CLEAR ele vai apagar o fundo pra desenhar o ImGui
		colorTargInfo.store_op = SDL_GPU_STOREOP_STORE;

		// renderiza o imgui por cima de tudo
		SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(context.GetCommandBuffer(), &colorTargInfo, 1, nullptr);
		ImGui_ImplSDLGPU3_RenderDrawData(ImGui::GetDrawData(), context.GetCommandBuffer(), renderPass);
		SDL_EndGPURenderPass(renderPass);
    }

    void ImGuiLayer::OnImGuiRender() {
		// implementado em cada layer
        //static bool show = true;
        //ImGui::ShowDemoWindow(&show);
		// aqui poderia ter um painel de controle da engine interno/debug
    }


	void ImGuiLayer::SetupCustomEditorStyle(float main_scale)
	{
		ImGuiStyle& style = ImGui::GetStyle();
		ImGuiIO& io = ImGui::GetIO();

		// -------------------------------------------------------------------------
		// 1. Espaçamentos e Proporções (mais respiro, visual limpo de editor)
		// -------------------------------------------------------------------------
		style.WindowPadding = ImVec2(8.0f, 8.0f);
		style.FramePadding = ImVec2(7.0f, 4.0f);
		style.CellPadding = ImVec2(4.0f, 3.0f);
		style.ItemSpacing = ImVec2(8.0f, 5.0f);
		style.ItemInnerSpacing = ImVec2(5.0f, 4.0f);
		style.IndentSpacing = 12.0f;
		style.ScrollbarSize = 10.0f;
		style.ScrollbarPadding = 3.0f;
		style.GrabMinSize = 10.0f;

		// -------------------------------------------------------------------------
		// 2. Bordas e Arredondamentos sutis
		// -------------------------------------------------------------------------
		style.WindowBorderSize = 1.0f;
		style.ChildBorderSize = 1.0f;
		style.PopupBorderSize = 1.0f;
		style.FrameBorderSize = 0.0f;
		style.TabBorderSize = 0.0f;
		style.TabBarBorderSize = 1.0f;
		style.TabBarOverlineSize = 2.0f;

		style.WindowRounding = 0.0f;
		style.ChildRounding = 3.0f;
		style.FrameRounding = 3.0f;
		style.PopupRounding = 4.0f;
		style.ScrollbarRounding = 4.0f;
		style.GrabRounding = 2.0f;
		style.TabRounding = 3.0f;

		style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
		style.WindowBorderHoverPadding = 6.0f;
		style.WindowMenuButtonPosition = ImGuiDir_None;
		style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
		style.SeparatorSize = 1.0f;
		style.SeparatorTextBorderSize = 1.0f;
		style.SeparatorTextAlign = ImVec2(0.0f, 0.5f);
		style.SeparatorTextPadding = ImVec2(0.0f, 4.0f);
		style.DockingSeparatorSize = 2.0f;

		// -------------------------------------------------------------------------
		// 3. Paleta Grafite Neutra (estilo CryEngine / Hazel)
		// Troque apenas os 3 vetores "accent" se quiser azul (ex.: 0.22, 0.50, 0.85)
		// -------------------------------------------------------------------------
		const ImVec4 accent = ImVec4(0.86f, 0.49f, 0.14f, 1.00f); // Âmbar CryEngine
		const ImVec4 accentHover = ImVec4(0.95f, 0.57f, 0.20f, 1.00f);
		const ImVec4 accentActive = ImVec4(0.72f, 0.39f, 0.09f, 1.00f);

		const ImVec4 bgDarkest = ImVec4(0.085f, 0.085f, 0.092f, 1.00f); // Dock / Menu / Barra de abas
		const ImVec4 bgWindow = ImVec4(0.135f, 0.135f, 0.145f, 1.00f); // Fundo dos painéis
		const ImVec4 bgChild = ImVec4(0.105f, 0.105f, 0.114f, 1.00f); // Áreas rebaixadas (Outliner)
		const ImVec4 bgFrame = ImVec4(0.080f, 0.080f, 0.088f, 1.00f); // Inputs / DragFloats

		ImVec4* colors = style.Colors;

		// Textos
		colors[ImGuiCol_Text] = ImVec4(0.90f, 0.90f, 0.92f, 1.00f);
		colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.50f, 0.54f, 1.00f);
		colors[ImGuiCol_TextSelectedBg] = ImVec4(accent.x, accent.y, accent.z, 0.32f);

		// Fundos principais (sólidos para visual nítido de estúdio)
		colors[ImGuiCol_WindowBg] = bgWindow;
		colors[ImGuiCol_ChildBg] = bgChild;
		colors[ImGuiCol_PopupBg] = ImVec4(0.110f, 0.110f, 0.120f, 0.98f);
		colors[ImGuiCol_MenuBarBg] = bgDarkest;
		colors[ImGuiCol_DockingEmptyBg] = bgDarkest;

		// Bordas e Separadores
		colors[ImGuiCol_Border] = ImVec4(0.060f, 0.060f, 0.065f, 1.00f);
		colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		colors[ImGuiCol_Separator] = ImVec4(0.24f, 0.24f, 0.26f, 0.85f);
		colors[ImGuiCol_SeparatorHovered] = accentHover;
		colors[ImGuiCol_SeparatorActive] = accentActive;

		// Inputs, Combos e DragFloats
		colors[ImGuiCol_FrameBg] = bgFrame;
		colors[ImGuiCol_FrameBgHovered] = ImVec4(0.125f, 0.125f, 0.138f, 1.00f);
		colors[ImGuiCol_FrameBgActive] = ImVec4(0.165f, 0.165f, 0.180f, 1.00f);

		// Barras de Título
		colors[ImGuiCol_TitleBg] = bgDarkest;
		colors[ImGuiCol_TitleBgActive] = ImVec4(0.105f, 0.105f, 0.115f, 1.00f);
		colors[ImGuiCol_TitleBgCollapsed] = bgDarkest;

		// Botões neutros
		colors[ImGuiCol_Button] = ImVec4(0.205f, 0.205f, 0.222f, 1.00f);
		colors[ImGuiCol_ButtonHovered] = ImVec4(0.275f, 0.275f, 0.296f, 1.00f);
		colors[ImGuiCol_ButtonActive] = accentActive;

		// Headers (componentes colapsáveis / seleção do Outliner)
		colors[ImGuiCol_Header] = ImVec4(0.195f, 0.195f, 0.212f, 1.00f);
		colors[ImGuiCol_HeaderHovered] = ImVec4(0.250f, 0.250f, 0.272f, 1.00f);
		colors[ImGuiCol_HeaderActive] = ImVec4(accent.x, accent.y, accent.z, 0.38f);

		// Abas (aba ativa "emenda" sem costura no fundo da janela)
		colors[ImGuiCol_Tab] = ImVec4(0.100f, 0.100f, 0.110f, 1.00f);
		colors[ImGuiCol_TabHovered] = ImVec4(0.210f, 0.210f, 0.228f, 1.00f);
		colors[ImGuiCol_TabSelected] = bgWindow;
		colors[ImGuiCol_TabSelectedOverline] = accent;
		colors[ImGuiCol_TabDimmed] = bgDarkest;
		colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.120f, 0.120f, 0.130f, 1.00f);
		colors[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(accent.x, accent.y, accent.z, 0.40f);

		// Scrollbars
		colors[ImGuiCol_ScrollbarBg] = ImVec4(0.085f, 0.085f, 0.092f, 0.60f);
		colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.26f, 0.26f, 0.28f, 1.00f);
		colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.35f, 0.38f, 1.00f);
		colors[ImGuiCol_ScrollbarGrabActive] = accent;

		// Checkmarks, Sliders, Resize e Docking
		colors[ImGuiCol_CheckMark] = accent;
		colors[ImGuiCol_SliderGrab] = ImVec4(0.42f, 0.42f, 0.46f, 1.00f);
		colors[ImGuiCol_SliderGrabActive] = accent;
		colors[ImGuiCol_ResizeGrip] = ImVec4(0.26f, 0.26f, 0.28f, 0.25f);
		colors[ImGuiCol_ResizeGripHovered] = accentHover;
		colors[ImGuiCol_ResizeGripActive] = accentActive;
		colors[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.45f);

		// Tabelas
		colors[ImGuiCol_TableHeaderBg] = ImVec4(0.110f, 0.110f, 0.120f, 1.00f);
		colors[ImGuiCol_TableBorderStrong] = ImVec4(0.070f, 0.070f, 0.078f, 1.00f);
		colors[ImGuiCol_TableBorderLight] = ImVec4(0.180f, 0.180f, 0.195f, 0.60f);

		// Multi-Viewports
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
			style.WindowRounding = 0.0f;
			style.Colors[ImGuiCol_WindowBg].w = 1.0f;
		}

		style.ScaleAllSizes(main_scale);
		style.FontScaleDpi = main_scale;
	}

}