#include "Camera.h"
#include <Platform/Window.h>
#include <Core/Application.h>

namespace LE {
	Camera::Camera(float nearP, float farP, float FOV, bool perspective) : 
		m_Near(nearP), m_Far(farP), m_FOV(FOV), m_Perspective(perspective), m_ViewMatrix(1.0f)
	{
		m_Window = &LE::LeandroApplication::Get().GetWindow().GetWindowProperties();
		RecalculateViewMatrix();
		RecalculateProjectionMatrix();
	}

	void Camera::RecalculateViewMatrix() {
		glm::mat4 transform = glm::translate(glm::mat4(1.0f), m_CameraPos) * glm::rotate(glm::mat4(1.0f), glm::radians(m_CameraRot.y), glm::vec3(0, 1, 0)) * glm::rotate(glm::mat4(1.0f), glm::radians(m_CameraRot.x), glm::vec3(1, 0, 0));

		m_U = glm::vec3(transform[0]);
		m_V = glm::vec3(transform[1]);
		m_N = -glm::vec3(transform[2]);

		m_ViewMatrix = glm::inverse(transform);
		m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
	}

	void Camera::OnResize() {
		if (m_Window->Width <= 0 || m_Window->Height <= 0) return;
		RecalculateProjectionMatrix();
		RecalculateViewMatrix();
	}

	void Camera::RecalculateProjectionMatrix() {
		if (m_Perspective) {
			m_ProjectionMatrix = glm::mat4(glm::perspectiveRH_ZO(glm::radians(m_FOV), (float)m_Window->Width / m_Window->Height, m_Near, m_Far));
		}
		else {
			m_ProjectionMatrix = glm::orthoRH_ZO(-8.0f * m_OrthoSize, 8.0f * m_OrthoSize, -4.5f * m_OrthoSize, 4.5f * m_OrthoSize, -m_Far, m_Far);
		}
		m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
	}

	bool Camera::SRU_SRT(const glm::vec3& worldPos, glm::vec3& outScreenPos) const
	{
		glm::vec4 clip = m_ViewProjectionMatrix * glm::vec4(worldPos, 1.0f);
		if ((clip.w <= 0.0001f || clip.z < 0.0f) || (clip.z > clip.w)) { return false; }
		glm::vec3 ndc = glm::vec3(clip) / clip.w;

		outScreenPos.x = (ndc.x * 0.5f + 0.5f) * (float)m_Window->Width;
		outScreenPos.y = (1.0f - (ndc.y * 0.5f + 0.5f)) * (float)m_Window->Height;
		outScreenPos.z = ndc.z;

		return true;
	}

	void Camera::SRT_SRU(float screenX, float screenY, glm::vec3& outOrigin, glm::vec3& outDirection) const {
		float ndcX = (2.0f * screenX / (float)m_Window->Width) - 1.0f;
		float ndcY = 1.0f - (2.0f * screenY / (float)m_Window->Height);

		glm::mat4 invViewProj = glm::inverse(m_ViewProjectionMatrix);

		if (m_Perspective) {
			glm::vec4 worldFar = invViewProj * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
			worldFar /= worldFar.w;

			outOrigin = m_CameraPos;
			outDirection = glm::normalize(glm::vec3(worldFar) - outOrigin);
		}
		else {
			glm::vec4 worldNear = invViewProj * glm::vec4(ndcX, ndcY, 0.0f, 1.0f);
			outOrigin = glm::vec3(worldNear);
			outDirection = m_N;
		}
	}

}
