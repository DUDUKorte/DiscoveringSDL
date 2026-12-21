#pragma once
#include <filesystem>
#include <memory>
#include <LeandroEditor.h>
#include <imgui.h>

class InspectorPanel {
public:
	InspectorPanel() {};
	inline void OnImGuiRender(LE::Entity& selectedEntity);
	inline bool& GetIsFocused() { return m_Focused; }

private:
	inline void OnImGuiRenderName(LE::Entity& selectedEntity);
	inline void OnImGuiRenderComponents(LE::Entity& selectedEntity);
	// Desenhar todos os components da entity
	inline void OnImGuiRenderTranformComponent(LE::Entity& selectedEntity);
	inline void OnImGuiRenderMaterialComponent(LE::Entity& selectedEntity);
	inline void OnImGuiRenderMeshComponent(LE::Entity& selectedEntity);
	inline void OnImGuiRenderLightComponent(LE::Entity& selectedEntity);
	inline void OnImGuiRenderScriptComponent(LE::Entity& selectedEntity);
	inline void OnImGuiRenderPhysicsComponent(LE::Entity& selectedEntity);

	// Helpers visuais estilo Hazel / CryEngine
	template<typename T, typename UIFunction>
	inline void DrawComponent(const char* name, LE::Entity& entity, bool removable, UIFunction uiFunction);
	inline static void DrawVec3Control(const char* label, glm::vec3& values, float resetValue = 0.0f, float speed = 0.01f, float columnWidth = 82.0f);
	inline static bool BeginPropertyTable(const char* id, float labelWidth = 112.0f);
	inline static void PropertyRowLabel(const char* label);
	inline static void DrawPathField(const std::string& fullPath);

private:
	LE::Entity m_LastRenamedEntt = LE::Entity();
	bool m_Focused = false;
};

template<typename T, typename UIFunction>
inline void InspectorPanel::DrawComponent(const char* name, LE::Entity& entity, bool removable, UIFunction uiFunction)
{
	if (!entity.HasComponent<T>()) {
		return;
	}

	const ImGuiTreeNodeFlags flags =
		ImGuiTreeNodeFlags_DefaultOpen |
		ImGuiTreeNodeFlags_Framed |
		ImGuiTreeNodeFlags_SpanAvailWidth |
		ImGuiTreeNodeFlags_AllowOverlap |
		ImGuiTreeNodeFlags_FramePadding;

	ImGui::PushID(name);

	const float rightEdge = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 5.0f));
	const float lineHeight = ImGui::GetFrameHeight();
	bool open = ImGui::TreeNodeEx("##Header", flags, "%s", name);
	ImGui::PopStyleVar();

	bool removeComponent = false;
	if (removable) {
		ImGui::SameLine();
		ImGui::SetCursorPosX(rightEdge - lineHeight);

		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 1.0f, 1.0f, 0.12f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 1.0f, 1.0f, 0.20f));
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
		if (ImGui::Button("...", ImVec2(lineHeight, lineHeight))) {
			ImGui::OpenPopup("ComponentSettings");
		}
		ImGui::PopStyleVar();
		ImGui::PopStyleColor(3);
		ImGui::SetItemTooltip("Component Options");

		if (ImGui::BeginPopup("ComponentSettings")) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.40f, 0.38f, 1.00f));
			if (ImGui::MenuItem("Remove Component")) {
				removeComponent = true;
			}
			ImGui::PopStyleColor();
			ImGui::EndPopup();
		}
	}

	if (open) {
		ImGui::Spacing();
		uiFunction();
		ImGui::Spacing();
		ImGui::TreePop();
	}

	ImGui::Spacing();

	if (removeComponent) {
		entity.RemoveComponent<T>();
	}

	ImGui::PopID();
}

inline void InspectorPanel::DrawVec3Control(const char* label, glm::vec3& values, float resetValue, float speed, float columnWidth)
{
	ImGui::PushID(label);

	const ImGuiStyle& style = ImGui::GetStyle();
	const float basePadY = style.FramePadding.y;
	const float lineHeight = ImGui::GetFontSize() + basePadY * 2.0f;
	const float buttonWidth = lineHeight * 0.85f;
	const float axisSpacing = 4.0f;

	if (ImGui::BeginTable("##Vec3Table", 2)) {
		ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, columnWidth);
		ImGui::TableSetupColumn("Values", ImGuiTableColumnFlags_WidthStretch);

		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%s", label);

		ImGui::TableSetColumnIndex(1);
		const float availWidth = ImGui::GetContentRegionAvail().x;
		const float totalDragWidth = availWidth - (buttonWidth * 3.0f) - (axisSpacing * 2.0f);
		const float dragWidth = (totalDragWidth > 30.0f) ? (totalDragWidth / 3.0f) : 10.0f;

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

		auto drawAxis = [&](const char* axisLabel, const char* dragId, float& value,
			const ImVec4& col, const ImVec4& colHover, const ImVec4& colActive, bool addTrailingGap) {
				ImGui::PushStyleColor(ImGuiCol_Button, col);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colHover);
				ImGui::PushStyleColor(ImGuiCol_ButtonActive, colActive);
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.95f, 0.96f, 1.00f));
				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, basePadY));
				if (ImGui::Button(axisLabel, ImVec2(buttonWidth, lineHeight))) {
					value = resetValue;
				}
				ImGui::PopStyleVar();
				ImGui::PopStyleColor(4);
				ImGui::SetItemTooltip("Click to reset %s to %.1f", axisLabel, resetValue);

				ImGui::SameLine(0.0f, 0.0f);
				ImGui::SetNextItemWidth(dragWidth);
				ImGui::DragFloat(dragId, &value, speed, 0.0f, 0.0f, "%.3f");

				if (addTrailingGap) {
					ImGui::SameLine(0.0f, axisSpacing);
				}
			};

		drawAxis("X", "##X", values.x, ImVec4(0.76f, 0.22f, 0.22f, 1.00f), ImVec4(0.88f, 0.29f, 0.29f, 1.00f), ImVec4(0.62f, 0.16f, 0.16f, 1.00f), true);
		drawAxis("Y", "##Y", values.y, ImVec4(0.25f, 0.56f, 0.25f, 1.00f), ImVec4(0.32f, 0.68f, 0.32f, 1.00f), ImVec4(0.19f, 0.44f, 0.19f, 1.00f), true);
		drawAxis("Z", "##Z", values.z, ImVec4(0.22f, 0.44f, 0.76f, 1.00f), ImVec4(0.29f, 0.54f, 0.88f, 1.00f), ImVec4(0.17f, 0.35f, 0.62f, 1.00f), false);

		ImGui::PopStyleVar();
		ImGui::EndTable();
	}

	ImGui::PopID();
}

inline bool InspectorPanel::BeginPropertyTable(const char* id, float labelWidth)
{
	if (ImGui::BeginTable(id, 2)) {
		ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, labelWidth);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
		return true;
	}
	return false;
}

inline void InspectorPanel::PropertyRowLabel(const char* label)
{
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	ImGui::AlignTextToFramePadding();
	ImGui::TextDisabled("%s", label);
	ImGui::TableSetColumnIndex(1);
	ImGui::SetNextItemWidth(-FLT_MIN);
}

inline void InspectorPanel::DrawPathField(const std::string& fullPath)
{
	const std::string displayName = fullPath.empty() ? "None" : std::filesystem::path(fullPath).filename().string();
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(displayName.c_str());
	if (!fullPath.empty()) {
		ImGui::SetItemTooltip("%s", fullPath.c_str());
	}
}

void InspectorPanel::OnImGuiRender(LE::Entity& selectedEntity)
{
	ImGui::Begin("Inspector");
	m_Focused = ImGui::IsWindowFocused();
	if (selectedEntity) {
		OnImGuiRenderName(selectedEntity);
		ImGui::Spacing();
		OnImGuiRenderComponents(selectedEntity);
	}
	else {
		ImGui::Spacing();
		ImGui::TextDisabled("Select an Entity in the Outliner.");
	}
	ImGui::End();
}

void InspectorPanel::OnImGuiRenderName(LE::Entity& selectedEntity)
{
	char nameBuffer[256];
	strncpy_s(nameBuffer, sizeof(nameBuffer), selectedEntity.GetName().c_str(), _TRUNCATE);

	ImGui::TextDisabled("Entity ID: %u", static_cast<uint32_t>(selectedEntity));
	ImGui::SetNextItemWidth(-FLT_MIN);
	if (ImGui::InputText("##EntityName", nameBuffer, sizeof(nameBuffer))) {
		if (!m_LastRenamedEntt) {
			m_LastRenamedEntt = selectedEntity;
		}
		if (m_LastRenamedEntt == selectedEntity) {
			selectedEntity.GetComponent<LE::NameComponent>().Name = std::string(nameBuffer);
		}
		else {
			m_LastRenamedEntt = selectedEntity;
		}
	}
}

void InspectorPanel::OnImGuiRenderComponents(LE::Entity& selectedEntity)
{
	DrawComponent<LE::TransformComponent>("Transform", selectedEntity, false, [&]() {
		OnImGuiRenderTranformComponent(selectedEntity);
		});

	DrawComponent<LE::MaterialComponent>("Material", selectedEntity, true, [&]() {
		OnImGuiRenderMaterialComponent(selectedEntity);
		});

	DrawComponent<LE::MeshComponent>("Mesh", selectedEntity, true, [&]() {
		OnImGuiRenderMeshComponent(selectedEntity);
		});

	DrawComponent<LE::LightComponent>("Light", selectedEntity, true, [&]() {
		OnImGuiRenderLightComponent(selectedEntity);
		});

	DrawComponent<LE::ScriptComponent>("Script", selectedEntity, true, [&]() {
		OnImGuiRenderScriptComponent(selectedEntity);
		});

	DrawComponent<LE::PhysicsComponent>("Physics", selectedEntity, true, [&]() {
		OnImGuiRenderPhysicsComponent(selectedEntity);
		});

	// Botão único "+ Add Component" com popup limpo
	ImGui::Separator();
	ImGui::Spacing();
	if (ImGui::Button("+ Add Component", ImVec2(-FLT_MIN, 0.0f))) {
		ImGui::OpenPopup("AddComponentPopup");
	}

	if (ImGui::BeginPopup("AddComponentPopup")) {
		bool anyAvailable = false;

		if (!selectedEntity.HasComponent<LE::MaterialComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Material")) {
				selectedEntity.AddComponent<LE::MaterialComponent>();
				ImGui::CloseCurrentPopup();
			}
		}

		if (!selectedEntity.HasComponent<LE::MeshComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Mesh")) {
				selectedEntity.AddComponent<LE::MeshComponent>();
				selectedEntity.GetComponent<LE::MeshComponent>().ObjPath = "./Assets/cubo.obj";
				selectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/cubo.obj");

				if (selectedEntity.HasComponent<LE::PhysicsComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
					LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
					LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
					physComp.BB.localMin = meshComp.RawMesh->LocalMin;
					physComp.BB.localMax = meshComp.RawMesh->LocalMax;
				}
				ImGui::CloseCurrentPopup();
			}
		}

		if (!selectedEntity.HasComponent<LE::LightComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Light")) {
				selectedEntity.AddComponent<LE::LightComponent>();
				ImGui::CloseCurrentPopup();
			}
		}

		if (!selectedEntity.HasComponent<LE::ScriptComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Script")) {
				std::string path = LE::AssetManager::OpenLuaFileDialog();
				if (!path.empty()) {
					selectedEntity.AddComponent<LE::ScriptComponent>();
					selectedEntity.GetComponent<LE::ScriptComponent>().ScriptPath = path;
				}
				ImGui::CloseCurrentPopup();
			}
		}

		if (!selectedEntity.HasComponent<LE::PhysicsComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Physics")) {
				selectedEntity.AddComponent<LE::PhysicsComponent>();
				LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
				if (selectedEntity.HasComponent<LE::MeshComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
					LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
					physComp.BB.localMin = meshComp.RawMesh->LocalMin;
					physComp.BB.localMax = meshComp.RawMesh->LocalMax;
				}
				ImGui::CloseCurrentPopup();
			}
		}

		if (!anyAvailable) {
			ImGui::TextDisabled("All components added");
		}

		ImGui::EndPopup();
	}
}

void InspectorPanel::OnImGuiRenderTranformComponent(LE::Entity& selectedEntity)
{
	LE::TransformComponent& transComp = selectedEntity.GetComponent<LE::TransformComponent>();
	DrawVec3Control("Position", transComp.Position, 0.0f, 0.05f);
	DrawVec3Control("Rotation", transComp.Rotation, 0.0f, 0.25f);
	DrawVec3Control("Scale", transComp.Scale, 1.0f, 0.05f);
}

void InspectorPanel::OnImGuiRenderMaterialComponent(LE::Entity& selectedEntity)
{
	LE::MaterialComponent& matComp = selectedEntity.GetComponent<LE::MaterialComponent>();
	if (BeginPropertyTable("MaterialTable")) {
		PropertyRowLabel("Base Color");
		ImGui::ColorEdit3("##BaseColor", glm::value_ptr(matComp.BaseColor));

		PropertyRowLabel("Ambient");
		ImGui::SliderFloat("##Ambient", &matComp.Ambient, 0.0f, 1.0f, "%.3f");

		PropertyRowLabel("Diffuse");
		ImGui::SliderFloat("##Diffuse", &matComp.Diffuse, 0.0f, 1.0f, "%.3f");

		PropertyRowLabel("Specular");
		ImGui::SliderFloat("##Specular", &matComp.Specular, 0.0f, 1.0f, "%.3f");

		PropertyRowLabel("Shininess");
		ImGui::DragFloat("##Shininess", &matComp.Shininess, 0.5f, 1.0f, 256.0f, "%.1f");

		PropertyRowLabel("Affected By Lights");
		ImGui::Checkbox("##AffectedByLights", &matComp.AffectedByLights);

		ImGui::EndTable();
	}
}

void InspectorPanel::OnImGuiRenderMeshComponent(LE::Entity& selectedEntity)
{
	LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
	if (BeginPropertyTable("MeshTable")) {
		PropertyRowLabel("Asset");
		DrawPathField(meshComp.ObjPath);

		PropertyRowLabel("Visible");
		ImGui::Checkbox("##Visible", &meshComp.Visible);

		PropertyRowLabel("Hidden In Game");
		ImGui::Checkbox("##HiddenInGame", &meshComp.HiddenInGame);

		ImGui::EndTable();
	}

	ImGui::Spacing();
	if (ImGui::Button("Load .obj", ImVec2(-FLT_MIN, 0.0f))) {
		std::string path = LE::AssetManager::OpenObjFileDialog();
		if (!path.empty()) {
			meshComp.RawMesh = LE::AssetManager::LoadMesh(path);
			meshComp.ObjPath = path;

			if (selectedEntity.HasComponent<LE::PhysicsComponent>() && meshComp.RawMesh) {
				LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
				physComp.BB.localMin = meshComp.RawMesh->LocalMin;
				physComp.BB.localMax = meshComp.RawMesh->LocalMax;
			}
		}
	}
}

void InspectorPanel::OnImGuiRenderLightComponent(LE::Entity& selectedEntity)
{
	LE::LightComponent& lightComp = selectedEntity.GetComponent<LE::LightComponent>();
	if (BeginPropertyTable("LightTable")) {
		PropertyRowLabel("Light Type");
		const char* lightTypes[] = { "Directional Light", "Point Light" };
		int currentLightType = (lightComp.Type == LE::LightType::Directional) ? 0 : 1;
		if (ImGui::Combo("##LightType", &currentLightType, lightTypes, IM_ARRAYSIZE(lightTypes))) {
			lightComp.Type = (currentLightType == 0) ? LE::LightType::Directional : LE::LightType::Point;
		}

		PropertyRowLabel("Color");
		ImGui::ColorEdit3("##LightColor", glm::value_ptr(lightComp.Color));

		PropertyRowLabel("Intensity");
		ImGui::DragFloat("##Intensity", &lightComp.Intensity, 0.5f, 0.0f, 500.0f, "%.2f");

		PropertyRowLabel("Max Distance");
		ImGui::DragFloat("##MaxDistance", &lightComp.MaxDistance, 10.0f, 1.0f, 100000.0f, "%.1f");

		ImGui::EndTable();
	}
}

void InspectorPanel::OnImGuiRenderScriptComponent(LE::Entity& selectedEntity)
{
	LE::ScriptComponent& scriptComp = selectedEntity.GetComponent<LE::ScriptComponent>();
	if (BeginPropertyTable("ScriptTable")) {
		PropertyRowLabel("Script");
		DrawPathField(scriptComp.ScriptPath);

		PropertyRowLabel("Tick");
		ImGui::Checkbox("##Tick", &scriptComp.TickEnabled);

		PropertyRowLabel("Input");
		ImGui::Checkbox("##Input", &scriptComp.InputEnabled);

		ImGui::EndTable();
	}

	ImGui::Spacing();
	if (ImGui::Button("Change Script", ImVec2(-FLT_MIN, 0.0f))) {
		std::string path = LE::AssetManager::OpenLuaFileDialog();
		if (!path.empty()) {
			scriptComp.ScriptPath = path;
		}
	}
}

void InspectorPanel::OnImGuiRenderPhysicsComponent(LE::Entity& selectedEntity)
{
	LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
	if (BeginPropertyTable("PhysicsTable")) {
		PropertyRowLabel("Simulate Physics");
		ImGui::Checkbox("##SimulatePhysics", &physComp.SimulatePhysics);

		PropertyRowLabel("Collision Enabled");
		ImGui::Checkbox("##CollisionEnabled", &physComp.CollisionEnabled);

		PropertyRowLabel("Draw Debug");
		ImGui::Checkbox("##DrawDebug", &physComp.BB.ShowDebug);

		PropertyRowLabel("Collision Channel");
		const char* channels[] = { "WorldStatic", "PlayerMesh", "TriggerMesh" };
		int currentChannel = static_cast<int>(physComp.Channel);
		if (ImGui::Combo("##CollisionChannel", &currentChannel, channels, IM_ARRAYSIZE(channels))) {
			physComp.Channel = static_cast<LE::CollisionChannel>(currentChannel);
		}

		ImGui::EndTable();
	}
}
