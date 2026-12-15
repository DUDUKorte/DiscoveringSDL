#pragma once
#include <LeandroEditor.h>
#include <imgui.h>
#include <filesystem>
#include "Scene/SceneSerializer.h"

class ControlPanel {
public:
	ControlPanel() {};

	void OnImGuiRender(LE::Scene* activeScene, LE::Entity& selectedEntity, Camera* camera);
	void OnImGuiRenderOutliner(LE::Scene* activeScene, LE::Entity& selectedEntity);
	void OnImGuiRenderCreateOpt(LE::Scene* activeScene, LE::Entity& selectedEntity);
	void OnImGuiRenderEditorModes();
	bool OnImGuiRenderGameOpt();
	void OnImGuiRenderRendererOpt(Camera* camera);
	void OnImGuiRenderProjectOpt(LE::Scene* activeScene);
private:

};

void ControlPanel::OnImGuiRender(LE::Scene* activeScene, LE::Entity& selectedEntity, Camera* camera)
{
	OnImGuiRenderOutliner(activeScene, selectedEntity);
	OnImGuiRenderCreateOpt(activeScene, selectedEntity);
	//OnImGuiRenderGameOpt();
	OnImGuiRenderRendererOpt(camera);
}


void ControlPanel::OnImGuiRenderOutliner(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
	ImGui::Begin("Control Panel");
	ImGui::SeparatorText("Outliner");

	if (ImGui::BeginChild("Entity Tree", ImVec2(0, 200), true)) {

		// Percorre todas as entidades da cena pegando o ID e o nome de cada uma
		auto view = activeScene->Reg().view<LE::NameComponent>();
		for (auto [entityID, tagComp] : view.each()) {
			LE::Entity entity{ entityID, activeScene };

			ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
			if (selectedEntity == entity) {
				node_flags |= ImGuiTreeNodeFlags_Selected;
			}

			// Converte o ID numérico da entidade em void* pro ImGui usar como chave única
			bool nodeOpen = ImGui::TreeNodeEx(
				(void*)(uintptr_t)(uint32_t)entity,
				node_flags,
				"%s",
				entity.GetName().c_str()
			);

			if (ImGui::IsItemClicked()) {
				selectedEntity = entity;
			}

			if (nodeOpen) {
				// Futuramente, os filhos (hierarquia pai/filho) entram aqui
				ImGui::TreePop();
			}
		}

	}
	ImGui::EndChild();
	ImGui::End();
}

void ControlPanel::OnImGuiRenderCreateOpt(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
	ImGui::Begin("Control Panel");
	// PARA CRIAR NOVSA MESGHES E SUB MESHES
	ImGui::Separator();
	if (ImGui::Button("Create Entity")) {
		selectedEntity = activeScene->CreateEntity("New Entity");
		selectedEntity.GetComponent<LE::NameComponent>().Name = "Entity_" + std::to_string(uint32_t(selectedEntity));
		selectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 0.0f };
	}
	ImGui::SameLine();
	if (ImGui::Button("Create SubMesh")) { // TODO: Fazer Sistema de SubMeshes!!!!!
		LE_TRACE("FUNCAO EM CONSTRUCAO!");
	}

	if (ImGui::Button("Import .OBJ")) {
		std::string selectedPath = LE::AssetManager::OpenObjFileDialog();

		if (!selectedPath.empty()) {
			std::string meshName = std::filesystem::path(selectedPath).stem().string();
			selectedEntity = activeScene->CreateEntity("Imported Entity");
			selectedEntity.AddComponent<LE::MaterialComponent>().BaseColor = { 0.4f, 0.4f, 0.4f };
			selectedEntity.AddComponent<LE::MeshComponent>().ObjPath = selectedPath;

			selectedEntity.GetComponent<LE::NameComponent>().Name = meshName + "_" + std::to_string(uint32_t(selectedEntity));
			selectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 0.0f };
			selectedEntity.GetComponent<LE::TransformComponent>().Scale = { 30.0f, 30.0f, 30.0f };
			selectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh(selectedPath);

			// TODO ChangeMode (MovePoly)
			LE_INFO("OBJ importado com sucesso: " + selectedPath);
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("Create New Light")) {
		selectedEntity = activeScene->CreateEntity("New Light");
		selectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 0.0f };
		selectedEntity.GetComponent<LE::NameComponent>().Name = "Light_" + std::to_string(uint32_t(selectedEntity));
		selectedEntity.AddComponent<LE::LightComponent>().Type = LE::LightType::Point; // cria point light por padrão
	}
	ImGui::End();
}

void ControlPanel::OnImGuiRenderEditorModes()
{
	ImGui::Begin("Control Panel");
	ImGui::SeparatorText("Editor Modes"); // TODO
	ImGui::End();
}

bool ControlPanel::OnImGuiRenderGameOpt()
{
	bool bReturning = false;
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	ImGui::Begin("Control Panel");
	ImGui::SeparatorText("Game Options");
	if (ImGui::Button("PLAY!")) { //TODO GameStarted variable!!!!
		LE_TRACE("Thank you for playing!");
		//EventBeginPlay(true); // TODO
		bReturning = true;
	}
	bool m_GameSimulate = false;
	ImGui::Checkbox("Simulate", &m_GameSimulate); // TODO

	// contador de fps
	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
	ImGui::End();

	return bReturning;
}

void ControlPanel::OnImGuiRenderRendererOpt(Camera* camera)
{
	ImGui::Begin("Control Panel");

	ImGui::SeparatorText("Renderer Options");
	const char* algorithms[] = { "Constant", "Gouraud", "Phong", "FastPhong" };
	int currentAlgo = static_cast<int>(LE::Renderer3D::LightAlgorithm);

	if (ImGui::Combo("Light Algorithm", &currentAlgo, algorithms, IM_ARRAYSIZE(algorithms))) {
		LE::Renderer3D::LightAlgorithm = static_cast<LE::LightAlgorithms>(currentAlgo);
	}

	ImGui::Checkbox("Wireframe Mode", &LE::Renderer3D::WireframeMode);
	if (ImGui::Checkbox("Perspective", &LE::Renderer3D::UsePerspective)) {
		// TODO Camera
		if (camera) {
 			camera->SetPerspective(LE::Renderer3D::UsePerspective);
 		}
	}

	ImGui::End();
}

void ControlPanel::OnImGuiRenderProjectOpt(LE::Scene* activeScene)
{
	ImGui::Begin("Control Panel");
	ImGui::SeparatorText("Project Options");

	if (ImGui::Button("Save Project")) {
		//OpenSaveProjectDialog(m_WindowProperties.Window);
		//SaveProject(); // TODO
		std::string path = LE::AssetManager::OpenSaveProjectDialog();
		if (!path.empty()) {
			LE::SceneSerializer::Serialize(activeScene, path);
		}
	}
	if (ImGui::Button("Load Project")) {
		//OpenSaveProjectDialog(m_WindowProperties.Window);
		//LoadProject(); // TODO
		std::string path = LE::AssetManager::OpenLoadProjectDialog();
		if (!path.empty()) {
			activeScene->Clear();
			LE::SceneSerializer::Deserialize(activeScene, path);
		}

	}
	ImGui::End();
}
