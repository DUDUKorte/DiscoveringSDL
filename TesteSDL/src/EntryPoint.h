#pragma once

#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL_main.h>
#include "Core/Application.h"

extern LE::LeandroApplication* CreateApplication();

inline SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
	// Inicialiar o log
	LeandroEditor::Log::Init();
	LE_CORE_TRACE("INITIALIZING EDITOR...");

	const auto app = CreateApplication();
	*appstate = app;

	LE_CORE_INFO("EDITOR INITIALIZED!");
	return SDL_APP_CONTINUE;
}

// Event callbacks
inline SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
	if (event->type == SDL_EVENT_QUIT) {
		return SDL_APP_SUCCESS;
	}

	LE::LeandroApplication::Get().OnEvent(event);

	return SDL_APP_CONTINUE;
}

inline SDL_AppResult SDL_AppIterate(void* appstate) {
	//LE::LeandroApplication* LeandroApp = static_cast<LE::LeandroApplication*>(appstate);
	LE::LeandroApplication::Get().Run();
	
	//if (app->GetGameStarted()) {
	//	LeandroApp->OnTick(app->GetDeltaTime());
	//}
	//app->UpdateAndRender();

	return SDL_APP_CONTINUE;
}

inline void SDL_AppQuit(void* appstate, SDL_AppResult result) {
	//quitar
	// Cleanup
	LE_CORE_TRACE("CLOSING EDITOR...");
	LE::LeandroApplication* app = &LE::LeandroApplication::Get();

	if (app) {
		delete app;
	}
}
