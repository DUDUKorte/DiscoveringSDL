#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <imgui.h>

#include <Platform/Window.h>

#include "Core/LeandroMath.h"
#include "Scene/BaseMesh.h"
#include "Scene/Mesh.h"
#include "Scene/MeshLight.h"
#include "Scripting/ScriptEngine.h"

#include "imgui_impl_sdlgpu3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "Renderer/GraphicsContext.h"

#ifndef LeandroColor
#define LeandroColor(r, g, b, a) \
	( ((uint32_t) ((a) * 255.0f + 0.5f) << 24) | \
	((uint32_t) ((b) * 255.0f + 0.5f) << 16) | \
	((uint32_t) ((g) * 255.0f + 0.5f) << 8) | \
	((uint32_t) ((r) * 255.0f + 0.5f)))
#endif

enum EEditMode { Selection = 0, CreatePoly, MovePoly, ScalePoly, RotatePoly, Navigation };

class Camera;

class EditorApp {
public:
	EditorApp();
	~EditorApp();

	SDL_AppResult Init();
	SDL_AppResult ProcessEvent(SDL_Event* event);
	SDL_AppResult UpdateAndRender();
	void Shutdown() const;

	// TODO: Remover isso dps
	inline int GetWidth() const { return m_Window->GetWidth(); }
	inline int GetHeight() const { return m_Window->GetHeight(); }
	inline bool GetGameStarted() const { return m_GameStarted; }
	inline LE::Window* GetWindow() const { return m_Window; }
	inline LE::GraphicsContext* GetContext() const { return m_GraphicsContext; }
	inline Camera* GetCamera() const { return m_Camera; }
	
	inline static glm::vec3& GetBGColor() { return m_BgColor; }
	inline static EditorApp* Get() { return m_Instance; }
	inline static double GetDeltaTime() { return deltaTime; }

	void LoadObjFile(std::string path, Mesh* mesh);
	void SubmitMesh(BaseMesh* newMesh);
	void PlaySound(const char* filepath, float gain = 0.5f);
	void SetHideCursor(bool hide) const;
	void RestartGame();

	static bool GetIsKeyPressed(SDL_Scancode ScanCode);
	
	inline static std::vector<BaseMesh*>& GetMeshList() { return m_GlobalMeshes; }
	inline static std::vector<MeshLight*>& GetLightList() { return m_GlobalMeshLights; }

	static EditorApp* m_Instance;
	static glm::vec3 m_BgColor;

private:
	void RenderUI();
	void ProcessMouseMotion(const SDL_Event* event);
	BaseMesh* GetActiveMesh() const;
	void OnChangeMode(EEditMode new_mode);
	void OnDestroySelectedMesh();

	// Game related 
	void EventBeginPlay(bool saveCache);
	void ResetScene();
	void ClearScene();
	void SaveProject();
	void LoadProject();

	static std::vector<std::string> split(const std::string& str, char delim);

private:
	// Estado do SDL e ImGUi
	//SDL_Window* m_Window = nullptr;
	//SDL_Renderer* m_Renderer = nullptr;

	LE::Window* m_Window = nullptr;
	LE::GraphicsContext* m_GraphicsContext = nullptr;
	Camera* m_Camera = nullptr;

	// Estado do editor
	EEditMode m_CurrentMode = Selection;
	EEditMode m_LastMode = Selection;

	ImVec4 m_ClearColor = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

	float m_CameraSpeed = 4.0f;
	bool m_bLMB = false;
	bool m_bRMB = false;
	bool m_GameStarted = false;
	bool m_GameSimulate = false;
	bool m_GameShouldRestart = false;
	nlohmann::json m_GameCache;

	// Delta time
	Uint64 new_deltaTime;
	Uint64 old_deltaTime = 0;
	static double deltaTime;
	double timeAcc = 0;

	// Meshes
	static std::vector<BaseMesh*> m_GlobalMeshes;
	static std::vector<MeshLight*> m_GlobalMeshLights;
	int m_CurrentMesh = -1;
	int m_CurrentSubMesh = -1;
	bool m_AltDuplicated = false;

	// Audio
	std::vector<SDL_AudioStream*> m_AudioStreams = {};
	SDL_AudioStream* m_MusicStream = nullptr;
	Uint8* m_WavBuffer = nullptr;
	Uint32 m_WavLength = 0;
};