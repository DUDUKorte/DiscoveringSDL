#pragma once
#include <memory>
#include <LeandroEditor.h>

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

private:
	LE::Entity m_LastRenamedEntt = LE::Entity();
	bool m_Focused = false;
};

void InspectorPanel::OnImGuiRender(LE::Entity& selectedEntity)
{
	ImGui::Begin("Inspector");
	m_Focused = ImGui::IsWindowFocused();
	if (selectedEntity) {
		OnImGuiRenderName(selectedEntity);
		OnImGuiRenderComponents(selectedEntity);
	}
	else {
		ImGui::TextDisabled("Select an Entity in the Outliner.");
	}
	ImGui::End();
}

void InspectorPanel::OnImGuiRenderName(LE::Entity& selectedEntity)
{
	// FINALMENTE CONSEGUI TROCAR O NOME NESA DESGRAÇA
	char nameBuffer[256];
	strncpy_s(nameBuffer, sizeof(nameBuffer), selectedEntity.GetName().c_str(), _TRUNCATE);
	ImGui::Text("Editing: %s", nameBuffer);

	if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
		if (!m_LastRenamedEntt) { // isso aqui é só p setar na primeira vez
			m_LastRenamedEntt = selectedEntity;
		}
		if (m_LastRenamedEntt == selectedEntity) { // evita problema de renomear um objeto recém selecionado pro nome do objeto anteriormente selecionado
			selectedEntity.GetComponent<LE::NameComponent>().Name = std::string(nameBuffer);
		} else { m_LastRenamedEntt = selectedEntity; } // atualiza o objeto selecionado pra começar a renomear só o novo objeto a partir do nome original dele
	}
}

void InspectorPanel::OnImGuiRenderComponents(LE::Entity& selectedEntity)
{
	ImGui::SeparatorText("Components");
	
	// TRANSFORM COMPONENT
	if (selectedEntity.HasComponent<LE::TransformComponent>()) {
		if(ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
			OnImGuiRenderTranformComponent(selectedEntity);
		}
	}

	// MATERIAL COMPONENT
	if (selectedEntity.HasComponent<LE::MaterialComponent>()) {
		if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
			OnImGuiRenderMaterialComponent(selectedEntity);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.18f, 0.18f, 1.0f));
			if (ImGui::Button("Remove Material Component")) { selectedEntity.RemoveComponent<LE::MaterialComponent>(); }
			ImGui::PopStyleColor(1);
		}
	}else {
		ImGui::Separator();
		if (ImGui::Button("Add Material")) { selectedEntity.AddComponent<LE::MaterialComponent>(); }
	}

	// MESH COMPONENT
	if (selectedEntity.HasComponent<LE::MeshComponent>()) {
		if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
			OnImGuiRenderMeshComponent(selectedEntity);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.18f, 0.18f, 1.0f));
			if (ImGui::Button("Remove Mesh Component")) { selectedEntity.RemoveComponent<LE::MeshComponent>(); }
			ImGui::PopStyleColor(1);
		}
	}else {
		ImGui::Separator();
		if (ImGui::Button("Add Mesh")) { 
			selectedEntity.AddComponent<LE::MeshComponent>();
			selectedEntity.GetComponent<LE::MeshComponent>().ObjPath = "./Assets/cubo.obj";
			selectedEntity.GetComponent<LE::MeshComponent>().RawMesh = LE::AssetManager::LoadMesh("./Assets/cubo.obj");

			if (selectedEntity.HasComponent<LE::PhysicsComponent>() && selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
				LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
				LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
				physComp.BB.localMin = meshComp.RawMesh->LocalMin;
				physComp.BB.localMax = meshComp.RawMesh->LocalMax;
			}
		}
	}

	// LIGHT COMPONENT
	if (selectedEntity.HasComponent<LE::LightComponent>()) {
		if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
			OnImGuiRenderLightComponent(selectedEntity);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.18f, 0.18f, 1.0f));
			if (ImGui::Button("Remove Light Component")) { selectedEntity.RemoveComponent<LE::LightComponent>(); }
			ImGui::PopStyleColor(1);
		}
	}else {
		ImGui::Separator();
		if (ImGui::Button("Add Light")) { selectedEntity.AddComponent<LE::LightComponent>(); }
	}

	// SCRIPT COMPONENT
	if (selectedEntity.HasComponent<LE::ScriptComponent>()) {
		if (ImGui::CollapsingHeader("Script", ImGuiTreeNodeFlags_DefaultOpen)) {
			OnImGuiRenderScriptComponent(selectedEntity);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.18f, 0.18f, 1.0f));
			if (ImGui::Button("Remove Script Component")) { selectedEntity.RemoveComponent<LE::ScriptComponent>(); }
			ImGui::PopStyleColor(1);
		}
	}else {
		ImGui::Separator();
		if (ImGui::Button("Add Script")) {
			std::string path = LE::AssetManager::OpenLuaFileDialog();
			if (!path.empty()) {
				selectedEntity.AddComponent<LE::ScriptComponent>();
				selectedEntity.GetComponent<LE::ScriptComponent>().ScriptPath = path;
			}
		}
	}

	// PHYSICS COMPONENT
	if (selectedEntity.HasComponent<LE::PhysicsComponent>()) {
		if (ImGui::CollapsingHeader("Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
			OnImGuiRenderPhysicsComponent(selectedEntity);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.18f, 0.18f, 1.0f));
			if (ImGui::Button("Remove Physics Component")) { selectedEntity.RemoveComponent<LE::PhysicsComponent>(); }
			ImGui::PopStyleColor(1);
		}
	}
	else {
		ImGui::Separator();
		if (ImGui::Button("Add Physics")) { 
			selectedEntity.AddComponent<LE::PhysicsComponent>();
			LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();
			if (selectedEntity.HasComponent<LE::MeshComponent>()) {
				if (selectedEntity.GetComponent<LE::MeshComponent>().RawMesh) {
					LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
					physComp.BB.localMin = meshComp.RawMesh->LocalMin;
					physComp.BB.localMax = meshComp.RawMesh->LocalMax;
				}
			}
		}
	}

}

void InspectorPanel::OnImGuiRenderTranformComponent(LE::Entity& selectedEntity)
{
	LE::TransformComponent& transComp = selectedEntity.GetComponent<LE::TransformComponent>();
	ImGui::DragFloat3("Position", glm::value_ptr(transComp.Position), 0.01f);
	ImGui::DragFloat3("Rotation", glm::value_ptr(transComp.Rotation), 0.01f);
	ImGui::DragFloat3("Scale", glm::value_ptr(transComp.Scale), 0.01f);

}

void InspectorPanel::OnImGuiRenderMaterialComponent(LE::Entity& selectedEntity)
{
	LE::MaterialComponent& matComp = selectedEntity.GetComponent<LE::MaterialComponent>();
	ImGui::ColorEdit3("BaseColor", glm::value_ptr(matComp.BaseColor));
	ImGui::SliderFloat("Ambient", &matComp.Ambient, 0.0f, 1.0f, "%.3f");
	ImGui::SliderFloat("Diffuse", &matComp.Diffuse, 0.0f, 1.0f, "%.3f");
	ImGui::SliderFloat("Specular", &matComp.Specular, 0.0f, 1.0f, "%.3f");
	ImGui::DragFloat("Sininess", &matComp.Shininess, 0.5f, 1.0f, 256.0f, "%.1f");
	ImGui::Checkbox("Affected By Lights", &matComp.AffectedByLights);

}

void InspectorPanel::OnImGuiRenderMeshComponent(LE::Entity& selectedEntity)
{
	LE::MeshComponent& meshComp = selectedEntity.GetComponent<LE::MeshComponent>();
	ImGui::Text(std::string("Path: " + meshComp.ObjPath).c_str());
	ImGui::Checkbox("Hidden In Game", &meshComp.HiddenInGame);
	ImGui::Checkbox("Visible", &meshComp.Visible);
	if (ImGui::Button("Load .obj")) {
		std::string path = LE::AssetManager::OpenObjFileDialog();
		if (!path.empty()) {
			meshComp.RawMesh = LE::AssetManager::LoadMesh(path);
			meshComp.ObjPath = path;

			// Atualiza a bounding box da mesh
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
	std::string type;
	switch (lightComp.Type) {
		case LE::LightType::Directional: type = "Directional"; break;
		case LE::LightType::Point: type = "Point"; break;
		default: type = "Unkown"; break;
	}

	const char* lightTypes[] = { "Directional Light", "Point Light" };
	int currentLightType = lightComp.Type == LE::LightType::Directional ? 0 : 1;
	if (ImGui::Combo("Light Type", &currentLightType, lightTypes, IM_ARRAYSIZE(lightTypes))) {
		lightComp.Type = (currentLightType == 0) ? LE::LightType::Directional : LE::LightType::Point;
	}

	ImGui::Text(std::string("Type: " + type).c_str());
	ImGui::ColorEdit3("Color", glm::value_ptr(lightComp.Color));
	ImGui::DragFloat("Intensity", &lightComp.Intensity, 0.5f, 0.0f, 500.0f, "%.2f");
	ImGui::DragFloat("Max Distance", &lightComp.MaxDistance, 10.0f, 1.0f, 100000.0f, "%.1f");

}

void InspectorPanel::OnImGuiRenderScriptComponent(LE::Entity& selectedEntity)
{
	LE::ScriptComponent& scriptComp = selectedEntity.GetComponent<LE::ScriptComponent>();
	
	ImGui::Text(std::string("Path: " + scriptComp.ScriptPath).c_str());
	ImGui::Checkbox("Tick", &scriptComp.TickEnabled);
	ImGui::Checkbox("Input", &scriptComp.InputEnabled);

	if (ImGui::Button("Change Script")) {
		std::string path = LE::AssetManager::OpenLuaFileDialog();
		if (!path.empty()) {
			scriptComp.ScriptPath = path;
		}
	}
}

void InspectorPanel::OnImGuiRenderPhysicsComponent(LE::Entity& selectedEntity)
{
	LE::PhysicsComponent& physComp = selectedEntity.GetComponent<LE::PhysicsComponent>();


	ImGui::Checkbox("Simulate Physics", &physComp.SimulatePhysics);
	ImGui::Checkbox("Collision Enabled", &physComp.CollisionEnabled);
	ImGui::Checkbox("Draw Debug", &physComp.BB.ShowDebug);

	const char* channels[] = { "WorldStatic", "PlayerMesh", "TriggerMesh" };
	int currentChannel = static_cast<int>(physComp.Channel);
	if (ImGui::Combo("Collision Channel", &currentChannel, channels, IM_ARRAYSIZE(channels))) {
		physComp.Channel = static_cast<LE::CollisionChannel>(currentChannel);
	}
}
