#pragma once
#include <LeandroEditor.h>
#include <imgui.h>
#include <ImGuizmo.h>
#include <filesystem>

enum class GuizmoOperation { None = 0, Translate, Rotate, Scale };
enum class GuizmoMode { Global = 0, Local };

class ControlPanel {
public:
	ControlPanel() {};

	inline void OnImGuiRender(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode, glm::vec3& bgColor);
	inline void OnImGuiRenderOutliner(LE::Scene* activeScene, LE::Entity& selectedEntity);
	inline void OnImGuiRenderCreateOpt(LE::Scene* activeScene, LE::Entity& selectedEntity);
	inline void OnImGuiRenderEditorModes(GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode);
	inline bool OnImGuiRenderGameOpt(glm::vec3& bgColor);
	inline void OnImGuiRenderRendererOpt(LE::Camera* camera);
	inline void OnImGuiRenderProjectOpt(LE::Scene* activeScene, LE::Entity& selectedEntity);
	// aimeudeusquefuncaogigante
	inline void OnImGuiRenderGuizmo(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode);

	inline void SetBeginPlayCallback(std::function<void()> func) { m_BeginPlayCallback = std::move(func); };

	inline bool& GetIsFocused() { return m_Focused; }

private:
	bool m_AltDuplicated = false;
	bool m_Focused = false;
	std::function<void()> m_BeginPlayCallback = nullptr;
};

void ControlPanel::OnImGuiRender(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode, glm::vec3& bgColor)
{
	ImGui::Begin("Control Panel");
	m_Focused = ImGui::IsWindowFocused();
	OnImGuiRenderOutliner(activeScene, selectedEntity);
	OnImGuiRenderCreateOpt(activeScene, selectedEntity);
	OnImGuiRenderEditorModes(guizmoOp, guizmoMode);
	OnImGuiRenderGameOpt(bgColor);
	OnImGuiRenderRendererOpt(camera);
	OnImGuiRenderProjectOpt(activeScene, selectedEntity);
	ImGui::End();
}


void ControlPanel::OnImGuiRenderOutliner(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
	ImGui::SeparatorText("Outliner");

	if (ImGui::BeginChild("Entity Tree", ImVec2(0, 200), true)) {
		m_Focused = m_Focused || ImGui::IsWindowFocused();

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
}

void ControlPanel::OnImGuiRenderCreateOpt(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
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
}

void ControlPanel::OnImGuiRenderEditorModes(GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode)
{
	ImGui::SeparatorText("Editor Modes"); // TODO

	const char* operations[] = { "None", "Translate", "Rotate", "Scale" };
	int currentOperation = static_cast<int>(guizmoOp);
	if (ImGui::Combo("Guizmo Operation", &currentOperation, operations, IM_ARRAYSIZE(operations))) {
		guizmoOp = static_cast<GuizmoOperation>(currentOperation);
	}

	const char* modes[] = { "Global", "Local" };
	int currentMode = static_cast<int>(guizmoMode);
	if (ImGui::Combo("Guizmo Mode", &currentMode, modes, IM_ARRAYSIZE(modes))) {
		guizmoMode = static_cast<GuizmoMode>(currentMode);
	}

}

bool ControlPanel::OnImGuiRenderGameOpt(glm::vec3& bgColor)
{
	bool bReturning = false;
	ImGuiIO& io = ImGui::GetIO(); (void)io;

	ImGui::SeparatorText("Game Options");
	if (ImGui::Button("PLAY!")) {
		if (m_BeginPlayCallback) {
			m_BeginPlayCallback();
		}
		bReturning = true;
	}

	ImGui::ColorEdit3("BG Color", glm::value_ptr(bgColor));

	// bool m_GameSimulate = false;
	// ImGui::Checkbox("Simulate", &m_GameSimulate); // TODO

	// contador de fps
	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);

	return bReturning;
}

void ControlPanel::OnImGuiRenderRendererOpt(LE::Camera* camera)
{
	ImGui::SeparatorText("Renderer Options");
	const char* algorithms[] = { "Constant", "Gouraud", "Phong", "FastPhong" };
	int currentAlgo = static_cast<int>(LE::Renderer3D::LightAlgorithm);

	if (ImGui::Combo("Light Algorithm", &currentAlgo, algorithms, IM_ARRAYSIZE(algorithms))) {
		LE::Renderer3D::LightAlgorithm = static_cast<LE::LightAlgorithms>(currentAlgo);
	}

	ImGui::Checkbox("Wireframe Mode", &LE::Renderer3D::WireframeMode);
	// TODO ARRUMAR O MODO ORTOGRÁFICO DEPOIS
/*	if (ImGui::Checkbox("Perspective", &LE::Renderer3D::UsePerspective)) {
		// TODO Camera
		if (camera) {
 			camera->SetPerspective(LE::Renderer3D::UsePerspective);
 		}
	}*/

}

void ControlPanel::OnImGuiRenderProjectOpt(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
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
			selectedEntity = LE::Entity();
			activeScene->Clear();
			LE::SceneSerializer::Deserialize(activeScene, path);
		}

	}
}

void ControlPanel::OnImGuiRenderGuizmo(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode)
{
	ImGuizmo::OPERATION imGuizmoOperation = ImGuizmo::TRANSLATE;
	ImGuizmo::MODE imGuizmoMode = ImGuizmo::WORLD;
	
	switch (guizmoOp) {
	case GuizmoOperation::None:
		return; break;
	case GuizmoOperation::Translate:
		imGuizmoOperation = ImGuizmo::TRANSLATE; break;
	case GuizmoOperation::Rotate:
		imGuizmoOperation = ImGuizmo::ROTATE; break;
	case GuizmoOperation::Scale:
		imGuizmoOperation = ImGuizmo::SCALE; break;
	default: break;
	}

	switch (guizmoMode) {
	case GuizmoMode::Global:
		imGuizmoMode = ImGuizmo::WORLD; break;
	case GuizmoMode::Local:
		imGuizmoMode = ImGuizmo::LOCAL; break;
	default: break;
	}

	ImGuizmo::SetOrthographic(!LE::Renderer3D::UsePerspective);

	//ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());

	ImVec2 vpMin = ImGui::GetItemRectMin();
	ImVec2 vpSize = ImGui::GetItemRectSize();

	ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
	ImGuizmo::SetRect(vpMin.x, vpMin.y, vpSize.x, vpSize.y);

	// DESGAMBIARRADO: aogra pega matrizes do alvy ray em vez de calcular tudo sempre 
	const glm::mat4& viewMatrix = camera->GetViewMatrix();
	const glm::mat4& projMatrix = camera->GetProjectionMatrix();
	glm::mat4 modelMatrix(1.0f);

	//ImGuizmo::DrawGrid(glm::value_ptr(viewMatrix), glm::value_ptr(projMatrix), glm::value_ptr(modelMatrix), 100.0f);

	LE::TransformComponent* transComp = &selectedEntity.GetComponent<LE::TransformComponent>();
	ImGuizmo::RecomposeMatrixFromComponents(
		glm::value_ptr(transComp->Position),
		glm::value_ptr(transComp->Rotation),
		glm::value_ptr(transComp->Scale),
		glm::value_ptr(modelMatrix));

	ImGuizmo::Manipulate(
		glm::value_ptr(viewMatrix),
		glm::value_ptr(projMatrix),
		imGuizmoOperation,
		imGuizmoMode,
		glm::value_ptr(modelMatrix));

	if (ImGuizmo::IsUsing()) {
		if (LE::Input::IsKeyPressed(SDL_SCANCODE_LALT) && !m_AltDuplicated) {
			m_AltDuplicated = true;
			selectedEntity = activeScene->CloneEntity({ selectedEntity, activeScene });

			transComp = &selectedEntity.GetComponent<LE::TransformComponent>();
			ImGuizmo::RecomposeMatrixFromComponents(
				glm::value_ptr(transComp->Position),
				glm::value_ptr(transComp->Rotation),
				glm::value_ptr(transComp->Scale),
				glm::value_ptr(modelMatrix));

			ImGuizmo::Manipulate(
				glm::value_ptr(viewMatrix),
				glm::value_ptr(projMatrix),
				imGuizmoOperation,
				imGuizmoMode,
				glm::value_ptr(modelMatrix));
		}
		ImGuizmo::DecomposeMatrixToComponents(
			glm::value_ptr(modelMatrix),
			glm::value_ptr(transComp->Position),
			glm::value_ptr(transComp->Rotation),
			glm::value_ptr(transComp->Scale));
	}
	else {
		m_AltDuplicated = false;
	}
}
