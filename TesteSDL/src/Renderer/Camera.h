#pragma once
#include "Utils/LeandroMath.h"
#include "Utils/CoreEditor.h"

class Camera {
public:
	Camera(float near, float far, float FOV, bool perspective, const WindowProperties& window);
	~Camera() = default;

	const glm::vec3& GetPos() const { return m_CameraPos; }
	const glm::vec2& GetRot() const { return m_CameraRot; }
	const glm::vec3 GetForward();

	void SetPos(const glm::vec3& newPos) { m_CameraPos = newPos; RecalculateViewMatrix(); }
	void SetRot(const glm::vec2& newRot) { m_CameraRot = newRot; RecalculateViewMatrix(); }

	const glm::mat4& GetViewMatrix() const { return m_ViewMatrix; }
	const glm::mat4& GetProjectionMatrix() const { return m_ProjectionMatrix; }
	const glm::mat4& GetViewProjectionMatrix() const { return m_ViewProjectionMatrix; }
	const glm::mat4& GetMappingMatrix() const { return m_MappingMatrix; }

private:
	glm::vec3 m_CameraPos = { 0.0f, 0.0f, 0.0f }; // VRP
	glm::vec2 m_CameraRot = { 0.0f, 0.0f };       // calcular P a partir disso
	
	// mudar se ficar ruim,
	int m_dp = 40;
	float m_Near;
	float m_Far;
	
	float m_Su, m_Sv;
	float m_FOV;
	float m_Umax, m_Vmax;
	bool m_Perspective = true;

	const WindowProperties& m_Window;

	// MATRIZES ALVY E OS ESQUILOS
	glm::mat4 m_ViewMatrix;
	glm::mat4 m_ProjectionMatrix;
	glm::mat4 m_ViewProjectionMatrix;
	glm::mat4 m_MappingMatrix;

	void RecalculateViewMatrix();
};