#pragma once
#include "Core/LeandroMath.h"
#include <CoreEditor.h>

namespace LE {
	struct WindowProperties;
}

class Camera {
public:
	Camera(float nearP, float farP, float FOV, bool perspective, const LE::WindowProperties& window);
	~Camera() = default;

	const glm::vec3& GetPos() const { return m_CameraPos; }
	const glm::vec2& GetRot() const { return m_CameraRot; }

	const glm::vec3& Get_N() const { return m_N; } // antigo forward
	const glm::vec3& Get_U() const { return m_U; }
	const glm::vec3& Get_V() const { return m_V; }

	bool IsPerspective() const { return m_Perspective; }
	float GetNear() const { return m_Near; }
	float GetFar() const { return m_Far; }
	float GetOrthoSize() const { return m_OrthoSize; }

	void SetPos(const glm::vec3& newPos) { m_CameraPos = newPos; RecalculateViewMatrix(); }
	void SetRot(const glm::vec2& newRot) { m_CameraRot = newRot; m_CameraRot.x = glm::clamp(m_CameraRot.x, -89.0f, 89.0f); RecalculateViewMatrix(); }
	void SetPerspective(bool perspective) { m_Perspective = perspective; RecalculateProjectionMatrix(); }
	void SetOrthoSize(float size) { m_OrthoSize = glm::max(1.0f, size); RecalculateProjectionMatrix(); }
	void SetFOV(float fov) { m_FOV = fov; RecalculateProjectionMatrix(); }
	void OnResize();

	const glm::mat4& GetViewMatrix() const { return m_ViewMatrix; }
	const glm::mat4& GetProjectionMatrix() const { return m_ProjectionMatrix; }
	const glm::mat4& GetViewProjectionMatrix() const { return m_ViewProjectionMatrix; }
	const glm::mat4& GetMappingMatrix() const { return m_MappingMatrix; }

	bool SRU_SRT(const glm::vec3& worldPos, glm::vec3& outScreenPos) const;
	void SRT_SRU(float screenX, float screenY, glm::vec3& outOrigin, glm::vec3& outDirection) const;

private:
	glm::vec3 m_CameraPos = { 0.0f, 0.0f, 0.0f }; // VRP
	glm::vec2 m_CameraRot = { 0.0f, 0.0f };       // calcular P a partir disso

	glm::vec3 m_N = { 0.0f, 0.0f, 1.0f };
	glm::vec3 m_V = { 0.0f, -1.0f, 0.0f };
	glm::vec3 m_U = { 1.0f, 0.0f, 0.0f };
	
	// mudar se ficar ruim,
	float m_dp = 40.0f;
	float m_Near;
	float m_Far;
	
	float m_Su, m_Sv;
	float m_FOV;
	float m_Umax, m_Vmax;
	bool m_Perspective = true;

	float m_OrthoSize = 690.0f;

	const LE::WindowProperties& m_Window;
	

	// MATRIZES ALVY E OS ESQUILOS
	glm::mat4 m_ViewMatrix = glm::mat4(1.0f);
	glm::mat4 m_ProjectionMatrix = glm::mat4(1.0f);
	glm::mat4 m_ViewProjectionMatrix = glm::mat4(1.0f);
	glm::mat4 m_MappingMatrix = glm::mat4(1.0f);

	void RecalculateViewMatrix();
	void RecalculateProjectionMatrix();
	void RecalculateMappingMatrix();
};