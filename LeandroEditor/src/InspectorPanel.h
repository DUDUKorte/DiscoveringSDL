#pragma once
#include <filesystem>
#include <memory>
#include <LeandroEngine.h>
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
	inline void OnImGuiRenderRigidBodyComponent(LE::Entity& selectedEntity);
	inline void OnImGuiRenderBoxColliderComponent(LE::Entity& selectedEntity);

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

	DrawComponent<LE::RigidBodyComponent>("Rigid Body", selectedEntity, true, [&]() {
		OnImGuiRenderRigidBodyComponent(selectedEntity);
		});

	DrawComponent<LE::BoxColliderComponent>("Box Collider", selectedEntity, true, [&]() {
		OnImGuiRenderBoxColliderComponent(selectedEntity);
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
				if (selectedEntity.HasComponent<LE::LightComponent>()) {
					selectedEntity.GetComponent<LE::MeshComponent>().ObjPath = "./Assets/sphere.glb";
					selectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/sphere.glb");
					selectedEntity.GetComponent<LE::TransformComponent>().Scale = { 0.5f, 0.5f, 0.5f };
				}
				else {
					selectedEntity.GetComponent<LE::MeshComponent>().ObjPath = "./Assets/cube.glb";
					selectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/cube.glb");
				}

				/*if (selectedEntity.HasComponent<LE::PhysicsComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
					LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
					LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
					physComp.BB.localMin = meshComp.RawMesh->LocalMin;
					physComp.BB.localMax = meshComp.RawMesh->LocalMax;
				}*/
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
				/*if (selectedEntity.HasComponent<LE::MeshComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
					LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
					physComp.BB.localMin = meshComp.RawMesh->LocalMin;
					physComp.BB.localMax = meshComp.RawMesh->LocalMax;
				}*/
				ImGui::CloseCurrentPopup();
			}
		}

		if (!selectedEntity.HasComponent<LE::RigidBodyComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Rigid Body")) {
				selectedEntity.AddComponent<LE::RigidBodyComponent>();
				ImGui::CloseCurrentPopup();
			}
		}

		if (!selectedEntity.HasComponent<LE::BoxColliderComponent>()) {
			anyAvailable = true;
			if (ImGui::MenuItem("Box Collider")) {
				auto& boxComp = selectedEntity.AddComponent<LE::BoxColliderComponent>();
				if (selectedEntity.HasComponent<LE::MeshComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
					const auto& rawMesh = selectedEntity.GetComponent<LE::MeshComponent>().RawMesh;
					boxComp.HalfExtends = glm::max((rawMesh->LocalMax - rawMesh->LocalMin) * 0.5f, glm::vec3(0.01f));
					boxComp.Offset = (rawMesh->LocalMax + rawMesh->LocalMin) * 0.5f;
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

	if (BeginPropertyTable("MaterialTable", 132.0f)) {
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

		if (selectedEntity.HasComponent<LE::MeshComponent>()) {
			PropertyRowLabel("Material Override");
			ImGui::Checkbox("##MaterialOverride", &matComp.MaterialOverride);
		}

		ImGui::EndTable();
	}

	if (!matComp.MaterialOverride || !selectedEntity.HasComponent<LE::MeshComponent>()) {
		return;
	}

	const auto& rawMesh = selectedEntity.GetComponent<LE::MeshComponent>().RawMesh;
	if (!rawMesh || rawMesh->SubMeshes.empty()) {
		ImGui::Spacing();
		ImGui::TextDisabled("No submeshes available to override.");
		return;
	}

	// Mantém o vetor sincronizado mesmo se a mesh da entidade for trocada
	if (matComp.TextureOverrides.size() != rawMesh->SubMeshes.size()) {
		matComp.TextureOverrides.clear();
		matComp.TextureOverrides.reserve(rawMesh->SubMeshes.size());
		for (const LE::SubMesh& sub : rawMesh->SubMeshes) {
			matComp.TextureOverrides.emplace_back(sub.Texture ? sub.Texture : LE::Renderer3D::s_WhiteTexture);
		}
	}

	ImGui::Spacing();
	ImGui::SeparatorText("Material Override");

	constexpr float thumbSize = 50.0f;
	constexpr float cellPadY = 8.0f;
	const float rowHeight = thumbSize + (cellPadY * 2.0f);
	const float estimatedHeight = static_cast<float>(matComp.TextureOverrides.size()) * rowHeight + 16.0f;
	const float childHeight = glm::clamp(estimatedHeight, rowHeight + 16.0f, 400.0f);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
	if (ImGui::BeginChild("TexturesOverride", ImVec2(0.0f, childHeight), ImGuiChildFlags_Borders)) {
		ImDrawList* drawList = ImGui::GetWindowDrawList();

		ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, cellPadY));
		if (ImGui::BeginTable("TexturesTable", 2, ImGuiTableFlags_BordersInnerH)) {
			ImGui::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed, 112.0f);
			ImGui::TableSetupColumn("Texture", ImGuiTableColumnFlags_WidthStretch);

			for (size_t i = 0; i < matComp.TextureOverrides.size(); i++) {
				ImGui::PushID(static_cast<int>(i));

				const LE::SubMesh& sub = rawMesh->SubMeshes[i];
				const std::shared_ptr<LE::TextureAsset>& defaultTex = sub.Texture ? sub.Texture : LE::Renderer3D::s_WhiteTexture;
				std::shared_ptr<LE::TextureAsset>& currentTex = matComp.TextureOverrides[i];
				if (!currentTex) {
					currentTex = defaultTex;
				}

				ImGui::TableNextRow();

				// Coluna 0: nome do slot centralizado na altura da miniatura
				ImGui::TableSetColumnIndex(0);
				const float col0StartY = ImGui::GetCursorPosY();
				ImGui::SetCursorPosY(col0StartY + glm::max(0.0f, (thumbSize - ImGui::GetTextLineHeight()) * 0.5f));
				const std::string slotLabel = (!sub.Name.empty() && sub.Name != "Null")
					? sub.Name
					: ("Slot " + std::to_string(i));
				ImGui::TextDisabled("%s", slotLabel.c_str());

				// Coluna 1: miniatura com moldura + texto e botão centralizados verticalmente
				ImGui::TableSetColumnIndex(1);
				const float rowStartY = ImGui::GetCursorPosY();

				if (currentTex && currentTex->GPUTexture) {
					ImTextureRef texture = (ImTextureRef)currentTex->GPUTexture;
					ImGui::Image(texture, ImVec2(thumbSize, thumbSize));
				}
				else {
					ImGui::Dummy(ImVec2(thumbSize, thumbSize));
				}
				drawList->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(72, 72, 80, 255), 2.0f);
				if (currentTex && !currentTex->FilePath.empty()) {
					ImGui::SetItemTooltip("%s", currentTex->FilePath.c_str());
				}

				ImGui::SameLine(0.0f, 10.0f);

				constexpr float innerGap = 4.0f;
				const float groupHeight = ImGui::GetTextLineHeight() + innerGap + ImGui::GetFrameHeight();
				const float groupOffsetY = glm::max(0.0f, (thumbSize - groupHeight) * 0.5f);

				ImGui::SetCursorPosY(rowStartY + groupOffsetY);
				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, innerGap));
				ImGui::BeginGroup();
				{
					const std::string& filePath = currentTex ? currentTex->FilePath : std::string();
					const std::string displayName = filePath.empty()
						? "Default (White)"
						: std::filesystem::path(filePath).filename().string();
					ImGui::TextUnformatted(displayName.c_str());
					if (!filePath.empty()) {
						ImGui::SetItemTooltip("%s", filePath.c_str());
					}

					if (ImGui::Button("Change Texture")) {
						std::string path = LE::AssetManager::OpenImageFileDialog();
						if (!path.empty()) {
							std::shared_ptr<LE::TextureAsset> newTexture = LE::AssetManager::LoadTexture(path);
							if (newTexture) {
								currentTex = newTexture;
							}
						}
					}

					if (currentTex != defaultTex) {
						ImGui::SameLine();
						if (ImGui::Button("Reset")) {
							currentTex = defaultTex;
						}
						ImGui::SetItemTooltip("Restore original submesh texture");
					}
				}
				ImGui::EndGroup();
				ImGui::PopStyleVar();

				ImGui::PopID();
			}

			ImGui::EndTable();
		}
		ImGui::PopStyleVar();
	}
	ImGui::EndChild();
	ImGui::PopStyleVar();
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

	//if (meshComp.RawMesh->SubMeshes.size() > 1) {
	//	if (ImGui::BeginChild("Textures")) {
	//		ImVec2 avail = ImGui::GetContentRegionAvail();
	//		for (size_t i = 0; i < meshComp.RawMesh->SubMeshes.size(); i++) {
	//			std::string texName = "Texture" + std::to_string(i);
	//			if (ImGui::BeginChild(texName.c_str(), { avail.x, 50.0f })) {
	//				ImGui::Image((ImTextureRef)meshComp.RawMesh->SubMeshes[i].Texture->GPUTexture, { 50.0f, 50.0f });
	//				ImGui::SameLine();
	//				ImGui::Text(std::string("Texture " + std::to_string(i)).c_str());
	//				ImGui::SameLine();
	//				if (ImGui::Button("Change Texture")) {
	//					LE_INFO("Should change texture: " + std::to_string(i));
	//				}
	//			}
	//			ImGui::EndChild();
	//		}
	//	}
	//	ImGui::EndChild();
	//}

	ImGui::Spacing();
	if (ImGui::Button("Import Model", ImVec2(-FLT_MIN, 0.0f))) {
		std::string path = LE::AssetManager::OpenObjFileDialog();
		if (!path.empty()) {
			meshComp.RawMesh = LE::AssetManager::LoadMesh(path);
			meshComp.ObjPath = path;

			/*if (selectedEntity.HasComponent<LE::PhysicsComponent>() && meshComp.RawMesh) {
				LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
				physComp.BB.localMin = meshComp.RawMesh->LocalMin;
				physComp.BB.localMax = meshComp.RawMesh->LocalMax;
			}*/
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

void InspectorPanel::OnImGuiRenderRigidBodyComponent(LE::Entity& selectedEntity)
{
	LE::RigidBodyComponent& rbComp = selectedEntity.GetComponent<LE::RigidBodyComponent>();

	if (BeginPropertyTable("RigidBodyTable", 118.0f)) {
		PropertyRowLabel("Motion Type");
		const char* motionTypes[] = { "Static", "Kinematic", "Dynamic" };
		int currentType = static_cast<int>(rbComp.Type);
		if (ImGui::Combo("##MotionType", &currentType, motionTypes, IM_ARRAYSIZE(motionTypes))) {
			rbComp.Type = static_cast<LE::MotionType>(currentType);
		}

		PropertyRowLabel("Friction");
		ImGui::SliderFloat("##Friction", &rbComp.Friction, 0.0f, 1.0f, "%.2f");

		PropertyRowLabel("Restitution");
		ImGui::SliderFloat("##Restitution", &rbComp.Restitution, 0.0f, 1.0f, "%.2f");

		if (rbComp.Type == LE::MotionType::Dynamic) {
			PropertyRowLabel("Mass (kg)");
			ImGui::DragFloat("##Mass", &rbComp.Mass, 0.1f, 0.001f, 10000.0f, "%.2f");

			PropertyRowLabel("Gravity Factor");
			ImGui::DragFloat("##GravityFactor", &rbComp.GravityFactor, 0.05f, -10.0f, 10.0f, "%.2f");

			PropertyRowLabel("Lock Rotation");
			ImGui::Checkbox("X##LockRotX", &rbComp.LockRotationX);
			ImGui::SameLine();
			ImGui::Checkbox("Y##LockRotY", &rbComp.LockRotationY);
			ImGui::SameLine();
			ImGui::Checkbox("Z##LockRotZ", &rbComp.LockRotationZ);
		}

		if (rbComp.RuntimeBodyId != 0xFFFFFFFF) {
			PropertyRowLabel("Runtime ID");
			ImGui::AlignTextToFramePadding();
			ImGui::TextDisabled("%u", rbComp.RuntimeBodyId);
		}

		ImGui::EndTable();
	}
}

void InspectorPanel::OnImGuiRenderBoxColliderComponent(LE::Entity& selectedEntity)
{
	LE::BoxColliderComponent& boxComp = selectedEntity.GetComponent<LE::BoxColliderComponent>();

	DrawVec3Control("Half Extends", boxComp.HalfExtends, 0.5f, 0.02f, 96.0f);
	boxComp.HalfExtends = glm::max(boxComp.HalfExtends, glm::vec3(0.01f));

	DrawVec3Control("Offset", boxComp.Offset, 0.0f, 0.02f, 96.0f);

	if (BeginPropertyTable("BoxColliderTable", 96.0f)) {
		PropertyRowLabel("Is Trigger");
		ImGui::Checkbox("##IsTrigger", &boxComp.IsTrigger);

		ImGui::EndTable();
	}

	if (selectedEntity.HasComponent<LE::MeshComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
		ImGui::Spacing();
		if (ImGui::Button("Fit to Mesh", ImVec2(-FLT_MIN, 0.0f))) {
			const auto& rawMesh = selectedEntity.GetComponent<LE::MeshComponent>().RawMesh;
			boxComp.HalfExtends = glm::max((rawMesh->LocalMax - rawMesh->LocalMin) * 0.5f, glm::vec3(0.01f));
			boxComp.Offset = (rawMesh->LocalMax + rawMesh->LocalMin) * 0.5f;
		}
	}
}