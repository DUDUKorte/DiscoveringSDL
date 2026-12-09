#include "EditorApp.h"
#include "Renderer/Renderer3D.h"
#include "Renderer/Camera.h"
#include "Core/Log.h"

#include <Physics/PhysicsEngine.h>

#include <iostream>
#include <string>
#include <numbers>
#include <random>
#include <algorithm>
#include <complex>
#include <fstream>
#include <nlohmann/json.hpp>

#include "ImGuizmo.h"
#include "imgui_impl_sdl3.h"
#include <Assets/AssetManager.h>

#include <Core/Application.h>

EditorApp* EditorApp::m_Instance = nullptr;
glm::vec3 EditorApp::m_BgColor = {0.2f, 0.2f, 0.2f};
double EditorApp::deltaTime = 0.0f;

std::vector<BaseMesh*> EditorApp::m_GlobalMeshes = {};
std::vector<MeshLight*> EditorApp::m_GlobalMeshLights = {};

EditorApp::EditorApp()
{
	m_Instance = this;
}

EditorApp::~EditorApp()
{
	delete m_Camera;
	m_Camera = nullptr;

	for (auto m : m_GlobalMeshes) {
		delete m;
	}
	m_GlobalMeshes.clear();
}

///////////////////////////////////////////////////////////
//////////////////////SHUTDOWN////////////////////////////
///////////////////////////////////////////////////////////
void EditorApp::Shutdown() const
{
	// TODO MOVER ISSO PRA PARTE DE SOM/AUDIO SHUTDOWN
	for (SDL_AudioStream* a : m_AudioStreams) {
		SDL_DestroyAudioStream(a);
	}

	//LE::Renderer3D::Shutdown();
	//m_GraphicsContext->Shutdown();
	//m_Window->Shutdown();

	SDL_Quit();
}
///////////////////////////////////////////////////////////
//////////////////////SHUTDOWN////////////////////////////
///////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////
///////////////////GET ACTIVE MESH/////////////////////////
///////////////////////////////////////////////////////////
BaseMesh* EditorApp::GetActiveMesh() const
{
	if (m_GlobalMeshes.empty() || m_CurrentMesh < 0 || m_CurrentMesh >= m_GlobalMeshes.size()) {
		return nullptr;
	}
	LE_CORE_ASSERT(m_CurrentMesh <= m_GlobalMeshes.size() && m_CurrentMesh >= 0, "Tentando acessar Mesh INVALIDA!");
	BaseMesh* mainMesh = m_GlobalMeshes[m_CurrentMesh];

	if (m_CurrentSubMesh >= 0 && m_CurrentSubMesh < mainMesh->GetSubMeshes().size()) {
		return mainMesh->GetSubMesh(m_CurrentSubMesh);
	}
	return mainMesh;
}
///////////////////////////////////////////////////////////
///////////////////GET ACTIVE MESH/////////////////////////
///////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////
/////////////////////PROCESS EVENTS////////////////////////
///////////////////////////////////////////////////////////
SDL_AppResult EditorApp::ProcessEvent(SDL_Event* event)
{
	ImGui_ImplSDL3_ProcessEvent(event);

	// Todas as meshes agora devem receber um event
	for (BaseMesh* m : m_GlobalMeshes) {
		if (m->GetInputEnabled() && m_GameStarted) {
			m->EventInput(event);
		}
	}

	if (event->type == SDL_EVENT_QUIT) {
		return SDL_APP_SUCCESS;
	}
	else if (event->type == SDL_EVENT_WINDOW_RESIZED) {
		m_Window->UpdateSize();		
		LE::Renderer3D::UpdateResize();
	}

	// Se o comando for absorvido pela UI, ignora os outros comandos
	ImGuiIO& io = ImGui::GetIO();

	/// EVENTOS DE TECLA PRESSIONADA ///////////////////////////////////////////////////////
	if (event->type == SDL_EVENT_KEY_DOWN) {
		SDL_KeyboardEvent e = event->key;

		// MODE SWITCH
		switch (e.key) {
		case SDLK_W: // Move polygons mode
			OnChangeMode(MovePoly);
			break;
		case SDLK_E: // Rotate polygons mode
			OnChangeMode(RotatePoly);
			break;
		case SDLK_R: // Scale polygons mode
			OnChangeMode(ScalePoly);
			break;
		case SDLK_Q: // Selection polygons mode
			OnChangeMode(Selection);
			break;
		case SDLK_DELETE:
			OnDestroySelectedMesh();
			break;
		case SDLK_ESCAPE:
			if (!m_GameStarted) { break; }
			m_GameStarted = false;
			SetHideCursor(false);
			OnChangeMode(Selection);
			ResetScene();
			break;
		case SDLK_F8: {
			if (m_GameStarted && m_GameSimulate) {
				SetHideCursor(false);
			}
			break;
		}
		case SDLK_F7: {
			if (m_GameStarted && m_GameSimulate) {
				SetHideCursor(true);
			}
			break;
		}
		default:
			break;
		}
	}
	else if (event->type == SDL_EVENT_KEY_UP) {
		SDL_KeyboardEvent e = event->key;
		switch (e.key) {
		default:
			break;
		}
	}
	// EVENTOS DE MOUSE PRESSIONADO ///////////////////////////////////////////////////////
	else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
		// Se o comando for absorvido pela UI, ignora os outros comandos
		if (io.WantCaptureMouse) {
			return SDL_APP_CONTINUE;
		}

		SDL_MouseButtonEvent e = event->button;
		if (e.button == 1) { // LMB
			glm::vec3 rayOrigin(0.0f);
			glm::vec3 rayDirection(0.0f, 0.0f, 1.0f);

			if (m_Camera) {
				m_Camera->SRT_SRU(static_cast<float>(e.x), static_cast<float>(e.y), rayOrigin, rayDirection);
			}

			RaycastHit hit = PhysicsEngine::Raycast(rayOrigin, rayDirection, 100000.0f, nullptr, false, true);

			// Seleciona a mesh
			if (hit.outHit) {
				auto it = std::ranges::find(m_GlobalMeshes, hit.other);
				if (it != m_GlobalMeshes.end()) {
					m_CurrentMesh = static_cast<int>(it - m_GlobalMeshes.begin());
					m_CurrentSubMesh = -1;
				}
			}
			m_bLMB = true; // mouse tá cliando :)
		}
		else if (e.button == 3) { // RMB
			if (!m_GameStarted) {
				m_bRMB = true;
				SetHideCursor(true);
				m_LastMode = m_CurrentMode;
				OnChangeMode(Navigation);
			}
		}
	}
	/// EVENTOS DE MOUSE "DESPRESSIONADO"? ///////////////////////////////////////////////////////
	else if (event->type == SDL_EVENT_MOUSE_BUTTON_UP) {	
		SDL_MouseButtonEvent e = event->button; // 
		if (e.button == 1) {
			m_bLMB = false;
		}
		else if (e.button == 3) { // RMB
			if (!m_GameStarted) {
				m_bRMB = false;
				SetHideCursor(false);
				// reseta o mouse pro centro da tela
				m_Window->WarpMouseToCenter();
				OnChangeMode(m_LastMode);
			}
		}
	}
	/// EVENTOS DO MOUSE SE MEXENDA ///////////////////////////////////////////////////////
	else if (event->type == SDL_EVENT_MOUSE_MOTION) {
		ProcessMouseMotion(event);
	}
	/// EVENTOS DO SCROLL DO MOUSE ///////////////////////////////////////////////////////
	else if (event->type == SDL_EVENT_MOUSE_WHEEL) {
		SDL_MouseWheelEvent e = event->wheel;
		if (m_bRMB) {
			if (LE::Renderer3D::UsePerspective) {
				m_CameraSpeed += 0.1f * e.y;
				m_CameraSpeed = glm::clamp(m_CameraSpeed, 0.1f, 10.0f);
			}
			else {
				m_Camera->SetOrthoSize(m_Camera->GetOrthoSize() - (10.0f * e.y));
			}
		}
	}

	return SDL_APP_CONTINUE;
}
///////////////////////////////////////////////////////////
/////////////////////PROCESS EVENTS////////////////////////
///////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////
//////////////////////MOUSE MOTION/////////////////////////
///////////////////////////////////////////////////////////
void EditorApp::ProcessMouseMotion(const SDL_Event* event)
{
	SDL_MouseButtonEvent e = event->button;
	if (m_bRMB && m_Camera) {
		glm::vec2 newRot = m_Camera->GetRot() + glm::vec2(-event->motion.yrel * 0.1f, event->motion.xrel * 0.1f);
		m_Camera->SetRot(newRot);
	}

	// Aqui é quando tá segurando o botão esquerdo do mouse
	if (m_bLMB) {

	}
}
///////////////////////////////////////////////////////////
//////////////////////MOUSE MOTION/////////////////////////
///////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////
///////////////////UPDATE AND RENDER///////////////////////
///////////////////////////////////////////////////////////
SDL_AppResult EditorApp::UpdateAndRender()
{
	//Calc delta Time
	//old_deltaTime = new_deltaTime;
	//new_deltaTime = SDL_GetPerformanceCounter();
	//deltaTime = (double)((new_deltaTime - old_deltaTime) * 1000 / (double)SDL_GetPerformanceFrequency());

	// movimento de câmera (gambiarra esquilística removida)
	if (m_bRMB && m_Camera) {
		float speed = m_CameraSpeed * static_cast<float>(deltaTime);
		glm::vec3 moveDir(0.0f);

		moveDir += m_Camera->Get_U() * static_cast<float>(GetIsKeyPressed(SDL_SCANCODE_D) - GetIsKeyPressed(SDL_SCANCODE_A));
		moveDir += m_Camera->Get_N() * static_cast<float>(GetIsKeyPressed(SDL_SCANCODE_W) - GetIsKeyPressed(SDL_SCANCODE_S));
		moveDir.y += static_cast<float>(GetIsKeyPressed(SDL_SCANCODE_Q) - GetIsKeyPressed(SDL_SCANCODE_E));

		m_Camera->SetPos(m_Camera->GetPos() + moveDir * speed);
	}

	// Desenhar o gizmo aqui
	BaseMesh* activeMesh = GetActiveMesh();
	if (activeMesh && m_Camera && activeMesh->GetType() != MeshTypes::Type2D && !(m_GameStarted || m_CurrentMode == EEditMode::Navigation || m_CurrentMode == EEditMode::Selection)) {
		ImGuizmo::SetOrthographic(!m_Camera->IsPerspective());

		ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());

		ImGuiViewport* mainViewport = ImGui::GetMainViewport();
		ImGuizmo::SetRect(mainViewport->Pos.x, mainViewport->Pos.y, mainViewport->Size.x, mainViewport->Size.y);

		// DESGAMBIARRADO: aogra pega matrizes do alvy ray em vez de calcular tudo sempre 
		const glm::mat4& viewMatrix = m_Camera->GetViewMatrix();
		const glm::mat4& projMatrix = m_Camera->GetProjectionMatrix();

		ImGuizmo::OPERATION op = ImGuizmo::TRANSLATE;
		if (m_CurrentMode == EEditMode::RotatePoly) { op = ImGuizmo::ROTATE; }
		else if (m_CurrentMode == EEditMode::ScalePoly) { op = ImGuizmo::SCALE; }

		glm::mat4 modelMatrix;
		Transform& t = activeMesh->GetTransform();
		ImGuizmo::RecomposeMatrixFromComponents(
			glm::value_ptr(t.Position),
			glm::value_ptr(t.Rotation),
			glm::value_ptr(t.Scale),
			glm::value_ptr(modelMatrix));

		ImGuizmo::Manipulate(
			glm::value_ptr(viewMatrix),
			glm::value_ptr(projMatrix),
			op,
			ImGuizmo::WORLD,
			glm::value_ptr(modelMatrix));

		if (ImGuizmo::IsUsing()) {
			if (GetIsKeyPressed(SDL_SCANCODE_LALT) && !m_AltDuplicated) {
				m_AltDuplicated = true;
				if (activeMesh->GetType() == MeshTypes::Type3D) {
					Mesh* copyMesh = new Mesh(*(static_cast<Mesh*>(activeMesh)));
					SubmitMesh(copyMesh);
				}
				else if (activeMesh->GetType() == MeshTypes::TypeLight) {
					MeshLight* copyMesh = new MeshLight(*(static_cast<MeshLight*>(activeMesh)));
					SubmitMesh(copyMesh);
				}

				m_CurrentMesh = (int)m_GlobalMeshes.size() - 1;
				activeMesh = GetActiveMesh();

				t = activeMesh->GetTransform();
				ImGuizmo::RecomposeMatrixFromComponents(
					glm::value_ptr(t.Position),
					glm::value_ptr(t.Rotation),
					glm::value_ptr(t.Scale),
					glm::value_ptr(modelMatrix));

				ImGuizmo::Manipulate(
					glm::value_ptr(viewMatrix),
					glm::value_ptr(projMatrix),
					op,
					ImGuizmo::LOCAL,
					glm::value_ptr(modelMatrix));
			}
			ImGuizmo::DecomposeMatrixToComponents(
				glm::value_ptr(modelMatrix),
				glm::value_ptr(t.Position),
				glm::value_ptr(t.Rotation),
				glm::value_ptr(t.Scale));
			activeMesh->MarkDirty();
		}
		else {
			m_AltDuplicated = false;
		}

	}
	
	for (size_t i = 0; i < m_GlobalMeshes.size(); i++) {
		BaseMesh* m = m_GlobalMeshes[i];
		// destroy meshes marcados com should destroy
		if (m->GetShouldDestroy()) {
			if (m->GetType() == MeshTypes::TypeLight) {
				std::erase(m_GlobalMeshLights, static_cast<MeshLight*>(m));
			}
			if (m->GetType() == MeshTypes::Type3D) {
				//LE::Renderer3D::ReleaseMeshGPU((Mesh&)*m);
				//SDL_ReleaseGPUBuffer(m_WindowProperties.GPUDevice, static_cast<Mesh*>(m)->GetGPUBuffer());
			}
			m_GlobalMeshes.erase(m_GlobalMeshes.begin() + i);
			delete m;
			if (m_CurrentMesh >= m_GlobalMeshes.size()) {
				m_CurrentMesh = m_GlobalMeshes.size() - 1;
			}
			continue;
		}

		// Run tick SEMPRE FICA PRIMEIRO (Calcula física/lógica -> cálcula desenho -> Mostra na tela)
		if (m_GameStarted && m->GetTickEnabled()) {
			m->EventTick((float)deltaTime);
		}
	}

	// Restart seguro (tava duplicando td se chamasse direto pelo lua)
	if (m_GameShouldRestart) {
		m_GameShouldRestart = false;
		ResetScene();
		EventBeginPlay(false);
	}
	
	// Atualiza a collisionEngine
	PhysicsEngine::UpdateAndCheckCollision(m_GlobalMeshes);
	if (!m_GameStarted || (m_GameSimulate && m_GameStarted)) {
		//PhysicsEngine::DrawDebugBoxes(m_GlobalMeshes, GetCamera(), LE::Renderer3D::UsePerspective);
	}
	
	// Roda a física
	if (m_GameStarted) {
		PhysicsEngine::ResolvePhysics(m_GlobalMeshes);
	}

	if (!m_GameStarted || m_GameSimulate) {
		//RenderUI();
	}

	//ImGui::Render();

	//if (!m_GraphicsContext->BeginFrame()) {
	//	return SDL_APP_CONTINUE; // ou failure, n sei
	//}

	//// Renderer3D:
	//LE::Renderer3D::BeginScene(m_BgColor);

	// Draw polygons
	//for (BaseMesh* m : m_GlobalMeshes) {
	//	// Desnha 3D!!!!
	//	if (m->GetType() != MeshTypes::Type2D && !(m->GetHiddenInGame() && m_GameStarted && !m_GameSimulate)) {
	//		LE::Renderer3D::DrawMesh((Mesh&)*m);
	//		//Renderer3D::DrawMeshGPU(static_cast<Mesh&>(*(m)), m_GraphicsContext->GetCommandBuffer(), renderPass3D);
	//	}
	//}

	//LE::Renderer3D::EndScene();

	//m_GraphicsContext->EndFrame();


	return SDL_APP_CONTINUE;
}
///////////////////////////////////////////////////////////
///////////////////UPDATE AND RENDER///////////////////////
///////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////
//////////////////////CHANGE MODE///////////////////////////
///////////////////////////////////////////////////////////
void EditorApp::OnChangeMode(EEditMode new_mode)
{
	if (BaseMesh* activeMesh = GetActiveMesh()) {
		switch (new_mode) {
		case CreatePoly:
			activeMesh->ResetTransform(GetWidth()/2, GetHeight()/2);
			break;
		default:
			if(m_CurrentMode == CreatePoly){ activeMesh->RestoreTransform(); }
			break;
		}
	}
	
	if (m_bRMB || m_GameStarted) {
		m_CurrentMode = Navigation;
		return;
	}

	m_CurrentMode = new_mode;
}

///////////////////////////////////////////////////////////
//////////////////////DETROY MESH///////////////////////////
///////////////////////////////////////////////////////////
void EditorApp::OnDestroySelectedMesh()
{
	if (m_CurrentSubMesh == -1) { // se for mesh pai
		if (m_GlobalMeshes.empty()){ return; }
		BaseMesh* markForDelete = m_GlobalMeshes[m_CurrentMesh];
		
		if (markForDelete->GetType() == MeshTypes::TypeLight) {
			auto it = std::ranges::find(m_GlobalMeshLights, markForDelete);
			m_GlobalMeshLights.erase(it);
		}
		if (markForDelete->GetType() == MeshTypes::Type3D) {
			//LE::Renderer3D::ReleaseMeshGPU((Mesh&)*markForDelete);
			//SDL_ReleaseGPUBuffer(m_WindowProperties.GPUDevice, static_cast<Mesh*>(markForDelete)->GetGPUBuffer());
		}

		m_GlobalMeshes.erase(m_GlobalMeshes.begin() + m_CurrentMesh);

		delete markForDelete;

		if (m_GlobalMeshes.empty()) {
			m_CurrentMesh = -1;
		}
		else {
			m_CurrentMesh = std::max(0, m_CurrentMesh - 1);
		}
		m_CurrentSubMesh = -1;
		LE_INFO("Mesh destroyed!");
	}
	else { // se for mesh filha
		BaseMesh* parent = m_GlobalMeshes[m_CurrentMesh];
		parent->removeSubMesh(m_CurrentSubMesh);

		m_CurrentSubMesh = -1;
		LE_INFO("Submesh destroyed!");
	}
}


void EditorApp::LoadObjFile(std::string path, Mesh* mesh)
{
	path = LE::AssetManager::ToRelativeAssetPath(path);
	if (path.empty()) {
		return;
	}
	// CARREGANDO UM ARQUIVO OBJ
	std::ifstream file;

	file.open(path, std::ifstream::in);
	if (!file.is_open()) { 
		LE_CORE_ERROR("FALHA AO ABRIR O ARQUIVO OBJ: " + path);
		return; 
	}

	std::string line;

	LE_CORE_INFO("Loading obj...");
	while (std::getline(file, line))
	{
		std::stringstream sstream(line);

		std::string prefix;
		sstream >> prefix;

		if (prefix.size() > 0)
		{
			if ("mtlib" == prefix)
			{
				// Carregar mtlib
				//LE_CORE_TRACE("LOAD MTLIB");
			}
			else if ("v" == prefix)
			{
				// vértices
				//LE_CORE_TRACE("LOAD VERTICES");
				// pegar os vértices
				glm::vec3 loadedVertex;
				sstream >> loadedVertex.x >> loadedVertex.y >> loadedVertex.z;

				mesh->addVertex(loadedVertex);

			}
			else if ("vn" == prefix)
			{
				// OS VN (VERTEX NORMAL) SÃO AS NORMAIS DOS VÉRTICES, NÃO DAS FACES!!
				// normals
				//LE_CORE_TRACE("LOAD NORMALS");
				glm::vec3 loadedNormal;
				sstream >> loadedNormal.x >> loadedNormal.y >> loadedNormal.z;

				mesh->addNormal(loadedNormal);
			}
			else if ("vt" == prefix)
			{
				// texture coordenadas
				//LE_CORE_TRACE("LOAD TEXTURE COORDS");

			}
			else if ("usemtl" == prefix)
			{
				//LE_CORE_TRACE("USE MTL");
				// mtl pelo jeito é tipo uma textura, vai indicar o nome do arquivo mtl na mesma pasta (ou o caminho)
				// aí lá no mtl vai ter o endereço/caminho/nome das texturas pra carregar

			}
			else if ("f" == prefix)
			{
				// @Mattsu TODO: Verificar aqui se a face f tem 3 vértices ou mais, se tiver 3, ok
				// se tiver 4 ou mais, aí marca sla um booleano ou algo assim pra fazer a triangulação da mesh aqui
				// assim que terminar o while, o problema é q provavelmente vai ter q descartar todo o vetor
				// de faces que foi salvo, os normais e etc... mas acontce nas melhores famílias né

				std::string indexGroup;
				std::vector<int> facesVertexIndices = {};
				glm::vec3 faceNormal = glm::vec3(0.0f);

				while (sstream >> indexGroup)
				{
					std::vector<std::string> indices = split(indexGroup, '/');
					facesVertexIndices.push_back(std::stoi(indices[0]) - 1);

					if (1 == indices.size())
					{

					}
					else if (2 == indices.size())
					{

					}
					else if (3 == indices.size())
					{

					}
					else
					{
						// ERROR
					}
				}

				// se tiver mais de 3 vértices
				if (facesVertexIndices.size() > 3) {
					// triangula a face em várias faces de 3 vértices
					for (size_t i = 1; i < facesVertexIndices.size() - 1; ++i) {
						std::vector<int> triangleIndices = { facesVertexIndices[0], facesVertexIndices[i], facesVertexIndices[i + 1] };

						// calcular o normal da face
						glm::vec3 vertexA = mesh->GetLocalVertices()[triangleIndices[0]];
						glm::vec3 vertexB = mesh->GetLocalVertices()[triangleIndices[1]];
						glm::vec3 vertexC = mesh->GetLocalVertices()[triangleIndices[2]];
						faceNormal = glm::normalize(glm::cross((vertexB - vertexA), (vertexC - vertexA)));

						mesh->addFace(triangleIndices, faceNormal);
					}
				}
				else if (facesVertexIndices.size() == 3) {

					// calcular o normal da face
					glm::vec3 vertexA = mesh->GetLocalVertices()[facesVertexIndices[0]];
					glm::vec3 vertexB = mesh->GetLocalVertices()[facesVertexIndices[1]];
					glm::vec3 vertexC = mesh->GetLocalVertices()[facesVertexIndices[2]];

					faceNormal = glm::normalize(glm::cross((vertexB - vertexA), (vertexC - vertexA)));

					mesh->addFace(facesVertexIndices, faceNormal);
				}
				else
				{
					continue;
				}
			}
		}
	}

	mesh->GetObj() = path;

	// calcular os vertexNormals
	mesh->GetVertexNormals() = std::vector<glm::vec3>(mesh->GetLocalVertices().size());
	for (face& f : mesh->GetFaces()) {
		glm::vec3 vertexA = mesh->GetLocalVertices()[f.vertices[0]];
		glm::vec3 vertexB = mesh->GetLocalVertices()[f.vertices[1]];
		glm::vec3 vertexC = mesh->GetLocalVertices()[f.vertices[2]];

		glm::vec3 faceNormal = glm::normalize(glm::cross((vertexC - vertexA), (vertexB - vertexA)));
		faceNormal = f.normal;
		for (int i : f.vertices) {
			mesh->GetVertexNormals()[i] += faceNormal;
		}
	}
	// normalizar os normais das vértices
	for (glm::vec3& vn : mesh->GetVertexNormals()) {
		if (glm::length(vn) <= 0) { continue; }
		vn = glm::normalize(vn);
	}

	// Calcular o minmax da BoundingBox dessa mesh
	glm::vec3 minV(FLT_MAX);
	glm::vec3 maxV(-FLT_MAX);
	for (const glm::vec3& v: mesh->GetLocalVertices()) {
		minV = glm::min(minV, v);
		maxV = glm::max(maxV, v);
	}
	mesh->GetBoundingBox().localMin = minV;
	mesh->GetBoundingBox().localMax = maxV;

	// Para poder utilizar a mesh no renderer de hardware
	//LE::Renderer3D::UploadMeshToGPU(*mesh);

	file.close();
}

void EditorApp::SubmitMesh(BaseMesh* newMesh)
{
	if (newMesh) {
		if (!newMesh->m_Parent) {
			m_GlobalMeshes.push_back(newMesh);
		}

		switch (newMesh->GetType())
		{
		case MeshTypes::Type2D:
			break;
		case MeshTypes::Type3D:
			if (newMesh->GetObj() != "None") {
				LoadObjFile(newMesh->GetObj(), static_cast<Mesh*>(newMesh));
			}
			break;
		case MeshTypes::TypeLight:
			if (newMesh->GetObj() != "None") {
				LoadObjFile(newMesh->GetObj(), static_cast<Mesh*>(newMesh));
			}
			m_GlobalMeshLights.push_back(static_cast<MeshLight*>(newMesh));
			break;
		case MeshTypes::TypeText:
			break;
		default:
			break;
		}
	}
}

void EditorApp::PlaySound(const char* filepath, float gain)
{
	SDL_AudioSpec spec;

	if (!SDL_LoadWAV(filepath, &spec, &m_WavBuffer, &m_WavLength)) {
		LE_CORE_ERROR("Falha ao carregar som %s", SDL_GetError());
		return;
	}

	SDL_AudioStream* new_MusicStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);

	if (!new_MusicStream) {
		LE_CORE_ERROR("Falaha ao abrir stream de audio %s", SDL_GetError());
		SDL_free(m_WavBuffer);
		return;
	}

	SDL_ResumeAudioStreamDevice(new_MusicStream);
	SDL_SetAudioStreamGain(new_MusicStream, gain);
	SDL_PutAudioStreamData(new_MusicStream, m_WavBuffer, m_WavLength);

	m_AudioStreams.emplace_back(new_MusicStream);

	SDL_free(m_WavBuffer);
}

void EditorApp::SetHideCursor(bool hide) const
{
	m_Window->SetRelativeMouseMode(hide);
}

bool EditorApp::GetIsKeyPressed(SDL_Scancode ScanCode)
{
	int numkeys = 0;
	const bool* keystate = SDL_GetKeyboardState(&numkeys);
	return keystate[ScanCode];
}



///////////////////////////////////////////////////////////
//////////////////////BEGIN PLAY///////////////////////////
///////////////////////////////////////////////////////////
void EditorApp::EventBeginPlay(bool saveCache)
{
	if (saveCache) {
		m_GameCache = nlohmann::json(); //reseta ele primeiro p n misturar cm outrous caches
		// salva um cache quando da play pra restaurar depois
		m_GameCache["meshes"] = nlohmann::json::array();
		for (BaseMesh* m : m_GlobalMeshes) {
			nlohmann::json mesh = m->Serialize();
			m_GameCache["meshes"].push_back(mesh);
		}
	}

	for (size_t i = 0; i < m_GlobalMeshes.size(); i++) {
		BaseMesh* m = m_GlobalMeshes[i];

		m->GetOutline() = false;
		m->GetFill() = true;
		m->BeginPlay();
	}
	OnChangeMode(EEditMode::Selection);
	m_GameStarted = true;
}

void EditorApp::RestartGame() {
	m_GameShouldRestart = true;
}

void EditorApp::ResetScene()
{
	ClearScene();

	for (nlohmann::json j : m_GameCache["meshes"]) {
		if (j["Type"] == MeshTypes::Type3D) {
			Mesh* newMesh = new Mesh("");
			newMesh->Deserialize(j);
			SubmitMesh(newMesh);
		}
		else if (j["Type"] == MeshTypes::TypeLight) {
			MeshLight* newLight = new MeshLight("");
			newLight->Deserialize(j);
			SubmitMesh(newLight);
		}
	}
}

void EditorApp::ClearScene()
{
	// parar todos os áudios
	for (SDL_AudioStream* a : m_AudioStreams) {
		SDL_DestroyAudioStream(a);
		m_AudioStreams.erase(std::find(m_AudioStreams.begin(), m_AudioStreams.end(), a));
	}
	// primeiro apaga tudo
	for (BaseMesh* m : m_GlobalMeshes) {
		if (m->GetType() == MeshTypes::Type3D) {
			//LE::Renderer3D::ReleaseMeshGPU((Mesh&)*m);
		}
		delete m;
	}
	m_GlobalMeshes.clear();
	m_GlobalMeshLights.clear();
	m_CurrentMesh = -1;
	m_CurrentSubMesh = -1;
}

void EditorApp::SaveProject() {
	std::string path = LE::AssetManager::OpenSaveProjectDialog();
	if (path.empty()) { return; }
	
	std::vector<std::string> splitPath = split(path, '\\');
	std::string projectName = splitPath[splitPath.size() - 1]; //Pega o nome do projeto (na teoria kkk)
	
	std::ofstream file;
	LE_CORE_WARN("SAVING PROJECT: [" + projectName + "]");
	LE_CORE_WARN("PROJECT PATH: " + path);

	file.open(path, std::ofstream::out);
	if (!file.is_open()) { 
		LE_CORE_ERROR("FALHA AO ABRIR O ARQUIVO DE PROJETO: " + path);
		return; 
	}
	
	nlohmann::json j;
	j["meshes"] = nlohmann::json::array();
	for (BaseMesh* m: m_GlobalMeshes) {
		nlohmann::json mesh = m->Serialize();
		j["meshes"].push_back(mesh);
	}
	
	file << j;
	file.close();
	LE_CORE_INFO("PROJECT SAVED!");
}

void EditorApp::LoadProject() {
	std::string path = LE::AssetManager::OpenLoadProjectDialog();
	if (path.empty()) { return; }
	ClearScene();
	
	std::vector<std::string> splitPath = split(path, '\\');
	std::string projectName = splitPath[splitPath.size() - 1]; //Pega o nome do projeto (na teoria kkk)

	LE_CORE_WARN("LOADING PROJECT: [" + projectName + "]");
	LE_CORE_WARN("PROJECT PATH: " + path);
	
	std::ifstream f(path);
	
	nlohmann::json data = nlohmann::json::parse(f);
	
	for (nlohmann::json j : data["meshes"]) {
		if (j["Type"] == MeshTypes::Type3D) {
			Mesh* newMesh = new Mesh("");
			newMesh->Deserialize(j);
			SubmitMesh(newMesh);
		}else if (j["Type"] == MeshTypes::TypeLight) {
			MeshLight* newLight = new MeshLight("");
			newLight->Deserialize(j);
			SubmitMesh(newLight);
		}
	}
	
	f.close();
	LE_CORE_INFO("PROJECT LOADED!");
}

std::vector<std::string> EditorApp::split(const std::string& str, char delim) {
	std::vector<std::string> items;
	std::stringstream sstream(str);
	std::string item;

	while (std::getline(sstream, item, delim))
		items.push_back(item);

	return items;
}
