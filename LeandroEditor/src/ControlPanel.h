#pragma once
#include <LeandroEngine.h>
#include <imgui.h>
#include <ImGuizmo.h>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>

enum class GuizmoOperation { None = 0, Translate, Rotate, Scale };
enum class GuizmoMode { Global = 0, Local };

class ControlPanel {
public:
	ControlPanel() {};

	inline void OnImGuiRender(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode, glm::vec3& bgColor);
	inline void OnImGuiRenderMainMenuBar(LE::Scene* activeScene, LE::Entity& selectedEntity);
	inline bool OnImGuiRenderViewportMenuBar(GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode, LE::Camera* camera = nullptr);
	inline void OnImGuiRenderOutliner(LE::Scene* activeScene, LE::Entity& selectedEntity);
	inline bool OnImGuiRenderGameOpt(glm::vec3& bgColor);
	inline void OnImGuiRenderGuizmo(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode);

	inline void SetBeginPlayCallback(std::function<void()> func) { m_BeginPlayCallback = std::move(func); };

	inline bool& GetIsFocused() { return m_Focused; }

private:
	inline static bool MatchesFilter(const std::string& name, const char* filter);

private:
	bool m_AltDuplicated = false;
	bool m_Focused = false;
	char m_OutlinerFilter[128] = "";
	std::function<void()> m_BeginPlayCallback = nullptr;
};

inline bool ControlPanel::MatchesFilter(const std::string& name, const char* filter)
{
	if (!filter || filter[0] == '\0') {
		return true;
	}

	std::string lowerName = name;
	std::string lowerFilter = filter;
	std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	std::transform(lowerFilter.begin(), lowerFilter.end(), lowerFilter.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return lowerName.find(lowerFilter) != std::string::npos;
}

void ControlPanel::OnImGuiRender(LE::Scene* activeScene, LE::Entity& selectedEntity, LE::Camera* camera, GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode, glm::vec3& bgColor)
{
	(void)camera;
	(void)guizmoOp;
	(void)guizmoMode;

	ImGui::Begin("Control Panel");
	m_Focused = ImGui::IsWindowFocused();
	OnImGuiRenderOutliner(activeScene, selectedEntity);
	OnImGuiRenderGameOpt(bgColor);
	ImGui::End();
}

void ControlPanel::OnImGuiRenderMainMenuBar(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
	if (!ImGui::BeginMenuBar()) {
		return;
	}

	const bool hasScene = (activeScene != nullptr);

	if (ImGui::BeginMenu("File")) {
		if (ImGui::MenuItem("Save Project", nullptr, false, hasScene)) {
			std::string path = LE::AssetManager::OpenSaveProjectDialog();
			if (!path.empty()) {
				LE::SceneSerializer::Serialize(activeScene, path);
			}
		}

		if (ImGui::MenuItem("Load Project", nullptr, false, hasScene)) {
			std::string path = LE::AssetManager::OpenLoadProjectDialog();
			if (!path.empty()) {
				selectedEntity = LE::Entity();
				activeScene->Clear();
				LE::SceneSerializer::Deserialize(activeScene, path);
			}
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Exit")) {
			/* LE::LeandroApplication::Get().Close(); */
		}

		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Add")) {
		if (ImGui::MenuItem("Entity", nullptr, false, hasScene)) {
			selectedEntity = activeScene->CreateEntity("New Entity");
			selectedEntity.GetComponent<LE::NameComponent>().Name = "Entity_" + std::to_string(uint32_t(selectedEntity));
			selectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 0.0f };
		}

		if (ImGui::MenuItem("Light", nullptr, false, hasScene)) {
			selectedEntity = activeScene->CreateEntity("New Light");
			selectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 0.0f };
			selectedEntity.GetComponent<LE::NameComponent>().Name = "Light_" + std::to_string(uint32_t(selectedEntity));
			selectedEntity.AddComponent<LE::LightComponent>().Type = LE::LightType::Point;
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Import Model", nullptr, false, hasScene)) {
			std::string selectedPath = LE::AssetManager::OpenObjFileDialog();

			if (!selectedPath.empty()) {
				std::string meshName = std::filesystem::path(selectedPath).stem().string();
				selectedEntity = activeScene->CreateEntity("Imported Entity");
				selectedEntity.AddComponent<LE::MaterialComponent>().BaseColor = { 1.0f, 1.0f, 1.0f };
				selectedEntity.AddComponent<LE::MeshComponent>().ObjPath = selectedPath;

				selectedEntity.GetComponent<LE::NameComponent>().Name = meshName + "_" + std::to_string(uint32_t(selectedEntity));
				selectedEntity.GetComponent<LE::TransformComponent>().Position = { 0.0f, 0.0f, 0.0f };
				selectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh(selectedPath);

				LE_INFO("OBJ importado com sucesso: " + selectedPath);
			}
		}

		if (ImGui::MenuItem("SubMesh")) {
			LE_TRACE("FUNCAO EM CONSTRUCAO!");
		}

		ImGui::EndMenu();
	}

	ImGui::EndMenuBar();
}

bool ControlPanel::OnImGuiRenderViewportMenuBar(GuizmoOperation& guizmoOp, GuizmoMode& guizmoMode, LE::Camera* camera)
{
	(void)camera;
	bool bBeginPlay = false;

	if (!ImGui::BeginMenuBar()) {
		return bBeginPlay;
	}

	const ImVec4 activeColor = ImVec4(0.86f, 0.49f, 0.14f, 1.00f);
	const ImVec4 activeHoverColor = ImVec4(0.95f, 0.57f, 0.20f, 1.00f);
	const ImVec4 activePressColor = ImVec4(0.72f, 0.39f, 0.09f, 1.00f);
	const ImVec4 activeTextColor = ImVec4(0.08f, 0.08f, 0.09f, 1.00f);
	const ImVec4 normalTextColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 0.0f));

	auto drawBarToggle = [&](const char* label, bool isActive) -> bool {
		if (isActive) {
			ImGui::PushStyleColor(ImGuiCol_Button, activeColor);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeHoverColor);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, activePressColor);
			ImGui::PushStyleColor(ImGuiCol_Text, activeTextColor);
		}
		else {
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 1.0f, 1.0f, 0.10f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 1.0f, 1.0f, 0.16f));
			ImGui::PushStyleColor(ImGuiCol_Text, normalTextColor);
		}

		bool clicked = ImGui::Button(label);
		ImGui::PopStyleColor(4);
		return clicked;
		};

	if (drawBarToggle("None", guizmoOp == GuizmoOperation::None)) { guizmoOp = GuizmoOperation::None; }
	ImGui::SetItemTooltip("No Gizmo");
	if (drawBarToggle("Translate", guizmoOp == GuizmoOperation::Translate)) { guizmoOp = GuizmoOperation::Translate; }
	ImGui::SetItemTooltip("Translate");
	if (drawBarToggle("Rotate", guizmoOp == GuizmoOperation::Rotate)) { guizmoOp = GuizmoOperation::Rotate; }
	ImGui::SetItemTooltip("Rotate");
	if (drawBarToggle("Scale", guizmoOp == GuizmoOperation::Scale)) { guizmoOp = GuizmoOperation::Scale; }
	ImGui::SetItemTooltip("Scale");

	ImGui::Separator();

	const char* modeLabel = (guizmoMode == GuizmoMode::Global) ? "Global###GuizmoMode" : "Local###GuizmoMode";
	if (ImGui::BeginMenu(modeLabel)) {
		if (ImGui::MenuItem("Global", nullptr, guizmoMode == GuizmoMode::Global)) { guizmoMode = GuizmoMode::Global; }
		if (ImGui::MenuItem("Local", nullptr, guizmoMode == GuizmoMode::Local)) { guizmoMode = GuizmoMode::Local; }
		ImGui::EndMenu();
	}

	ImGui::Separator();

	if (ImGui::BeginMenu("Rendering")) {
		if (ImGui::BeginMenu("Light Algorithm")) {
			const char* algorithms[] = { "Constant", "Gouraud", "Phong", "FastPhong" };
			for (int i = 0; i < IM_ARRAYSIZE(algorithms); i++) {
				const bool selected = (static_cast<int>(LE::Renderer3D::LightAlgorithm) == i);
				if (ImGui::MenuItem(algorithms[i], nullptr, selected)) {
					LE::Renderer3D::LightAlgorithm = static_cast<LE::LightAlgorithms>(i);
				}
			}
			ImGui::EndMenu();
		}

		ImGui::Separator();
		ImGui::MenuItem("Wireframe Mode", nullptr, &LE::Renderer3D::WireframeMode);
		ImGui::Separator();
		ImGui::MenuItem("Draw Collisions", nullptr, &LE::Renderer3D::DebugDrawEnabled);

		// TODO ARRUMAR O MODO ORTOGRÁFICO DEPOIS
		/*if (ImGui::MenuItem("Perspective", nullptr, &LE::Renderer3D::UsePerspective)) {
			if (camera) {
				camera->SetPerspective(LE::Renderer3D::UsePerspective);
			}
		}*/

		ImGui::EndMenu();
	}

	const float playBtnW = 62.0f;
	const float availX = ImGui::GetContentRegionAvail().x;
	if (availX > playBtnW + 8.0f) {
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + availX - playBtnW);
	}
	else {
		ImGui::Separator();
	}

	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.45f, 0.27f, 1.00f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.21f, 0.56f, 0.34f, 1.00f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.35f, 0.21f, 1.00f));
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.96f, 0.95f, 1.00f));
	if (ImGui::Button("PLAY!", ImVec2(playBtnW, 0.0f))) {
		if (m_BeginPlayCallback) {
			m_BeginPlayCallback();
		}
		bBeginPlay = true;
	}
	ImGui::PopStyleColor(4);

	ImGui::PopStyleVar();
	ImGui::EndMenuBar();

	return bBeginPlay;
}

void ControlPanel::OnImGuiRenderOutliner(LE::Scene* activeScene, LE::Entity& selectedEntity)
{
	ImGui::SeparatorText("Outliner");

	if (!activeScene) {
		ImGui::TextDisabled("No active scene.");
		return;
	}

	const ImGuiStyle& style = ImGui::GetStyle();
	const bool hasFilter = m_OutlinerFilter[0] != '\0';
	const float clearBtnSize = ImGui::GetFrameHeight();

	ImGui::PushID("OutlinerSearch");
	ImGui::SetNextItemWidth(hasFilter ? (ImGui::GetContentRegionAvail().x - clearBtnSize - style.ItemSpacing.x) : -FLT_MIN);
	ImGui::InputTextWithHint("##Filter", "Search entities...", m_OutlinerFilter, sizeof(m_OutlinerFilter));
	if (hasFilter) {
		ImGui::SameLine();
		if (ImGui::Button("X", ImVec2(clearBtnSize, clearBtnSize))) {
			m_OutlinerFilter[0] = '\0';
		}
		ImGui::SetItemTooltip("Clear filter");
	}
	ImGui::PopID();

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, 2.0f));
	if (ImGui::BeginChild("Entity Tree", ImVec2(0.0f, -68.0f), true)) {
		m_Focused = m_Focused || ImGui::IsWindowFocused();

		auto view = activeScene->Reg().view<LE::NameComponent>();
		for (auto [entityID, tagComp] : view.each()) {
			LE::Entity entity{ entityID, activeScene };
			const std::string& entityName = entity.GetName();

			if (!MatchesFilter(entityName, m_OutlinerFilter)) {
				continue;
			}

			const bool isSelected = (selectedEntity == entity);
			ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;
			if (isSelected) {
				nodeFlags |= ImGuiTreeNodeFlags_Selected;
			}

			if (isSelected) {
				ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.86f, 0.49f, 0.14f, 0.28f));
				ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.86f, 0.49f, 0.14f, 0.38f));
			}

			ImGui::TreeNodeEx(
				(void*)(uintptr_t)(uint32_t)entity,
				nodeFlags,
				"%s",
				entityName.c_str()
			);

			if (isSelected) {
				ImGui::PopStyleColor(2);
			}

			if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
				selectedEntity = entity;
			}
		}

		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
			selectedEntity = LE::Entity();
		}
	}
	ImGui::EndChild();
	ImGui::PopStyleVar();
}

bool ControlPanel::OnImGuiRenderGameOpt(glm::vec3& bgColor)
{
	ImGuiIO& io = ImGui::GetIO(); (void)io;

	ImGui::Spacing();
	ImGui::SeparatorText("Scene");

	if (ImGui::BeginTable("GameOptTable", 2)) {
		ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 76.0f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("BG Color");
		ImGui::TableSetColumnIndex(1);
		ImGui::SetNextItemWidth(-FLT_MIN);
		ImGui::ColorEdit3("##BGColor", glm::value_ptr(bgColor));

		ImGui::EndTable();
	}

	const float ms = (io.Framerate > 0.0f) ? (1000.0f / io.Framerate) : 0.0f;
	ImGui::TextDisabled("%.1f FPS  |  %.3f ms/frame", io.Framerate, ms);

	return false;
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

	ImVec2 vpMin = ImGui::GetItemRectMin();
	ImVec2 vpSize = ImGui::GetItemRectSize();

	ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
	ImGuizmo::SetRect(vpMin.x, vpMin.y, vpSize.x, vpSize.y);

	const glm::mat4& viewMatrix = camera->GetViewMatrix();
	const glm::mat4& projMatrix = camera->GetProjectionMatrix();
	glm::mat4 modelMatrix(1.0f);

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
