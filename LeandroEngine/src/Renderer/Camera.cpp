#include "Camera.h"
#include <Platform/Window.h>
#include <Core/Application.h>

Camera::Camera(float nearP, float farP, float FOV, bool perspective)
	: m_Near(nearP), m_Far(farP), m_FOV(FOV), m_Perspective(perspective){
	m_Window = &LE::LeandroApplication::Get().GetWindow().GetWindowProperties();

	RecalculateViewMatrix();
	RecalculateProjectionMatrix();
	RecalculateMappingMatrix();
}

void Camera::OnResize()
{
	if (m_Window->Width <= 0 || m_Window->Height <= 0) return;
	RecalculateProjectionMatrix();
	RecalculateMappingMatrix();
}

void Camera::RecalculateViewMatrix()
{
	// A = translação do VRP ao centro
	glm::mat4 matA = {
		{1.0f,           0.0f,           0.0f,           0.0f},
		{0.0f,           1.0f,           0.0f,           0.0f},
		{0.0f,           0.0f,           1.0f,           0.0f},
		{-m_CameraPos.x, -m_CameraPos.y, -m_CameraPos.z, 1.0f}
	};

	// B = transformação de coordenadas do mundo para espaço da câmera
	glm::vec3 Y = { 0.0f, -1.0f, 0.0f };

	// N calculado com a rotaçao da camera
	glm::vec3 N = { 0.0f, 0.0f, 1.0f };
	N = glm::rotateX(N, glm::radians(m_CameraRot.x));
	N = glm::rotateY(N, glm::radians(m_CameraRot.y));
	
	m_N = glm::normalize(N);
	m_V = glm::normalize(Y - glm::dot(Y, m_N) * m_N);
	m_U = glm::normalize(glm::cross(m_N, m_V));

	glm::mat4 matB = {
		{m_U.x,  m_V.x,  m_N.x,  0.0f},
		{m_U.y,  m_V.y,  m_N.y,  0.0f},
		{m_U.z,  m_V.z,  m_N.z,  0.0f},
		{0.0f,   0.0f,   0.0f,   1.0f}
	};

	// viewMatrix
	m_ViewMatrix = matB * matA;
	m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
}

void Camera::RecalculateProjectionMatrix()
{
	if (m_Window->Width <= 0 || m_Window->Height <= 0) return;

	// D = escala para converter a pirâmide de visão da câmera em um tronco de pirâmide
	glm::mat4 matD(1.0f);

	if (m_Perspective) {
		m_Sv = m_dp * glm::tan(glm::radians(m_FOV / 2.0f));
		m_Su = m_Sv * ((float)m_Window->Width / (float)m_Window->Height);

		matD = {
			{m_dp/(m_Su*m_Far), 0.0f,               0.0f,       0.0f},
			{0.0f,              m_dp/(m_Sv*m_Far),  0.0f,       0.0f},
			{0.0f,              0.0f,               1.0f/m_Far, 0.0f},
			{0.0f,              0.0f,               0.0f,       1.0f}
		};
	}
	else {
		m_Sv = m_OrthoSize; //(float)m_Window.Height / 2.0f;
		m_Su = m_Sv * ((float)m_Window->Width / (float)m_Window->Height);

		matD = {
			{1.0f/m_Su, 0.0f,      0.0f,       0.0f},
			{0.0f,      1.0f/m_Sv, 0.0f,       0.0f},
			{0.0f,      0.0f,      1.0f/m_Far, 0.0f},
			{0.0f,      0.0f,      0.0f,       1.0f}
		};
	}

	// P = matriz de perspectiva
	glm::mat4 matP(1.0f);

	if (m_Perspective) {
		matP = {
			{1.0f, 0.0f, 0.0f,                   0.0f},
			{0.0f, 1.0f, 0.0f,                   0.0f},
			{0.0f, 0.0f, m_Far/(m_Far-m_Near),   1.0f},
			{0.0f, 0.0f, -m_Near/(m_Far-m_Near), 0.0f}
		};
	}

	// projectionMatrix
	m_ProjectionMatrix = matP * matD;
	m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
}

void Camera::RecalculateMappingMatrix()
{
	if (m_Window->Width <= 0 || m_Window->Height <= 0) return;

	// K = escala e translação de 0,5 para normalizar X, Y e Z
	glm::mat4 matK = {
		{0.5f, 0.0f, 0.0f, 0.0f},
		{0.0f, 0.5f, 0.0f, 0.0f},
		{0.0f, 0.0f, 1.0f, 0.0f},
		{0.5f, 0.5f, 0.0f, 1.0f}
	};

	// L = escala e translação para resolução da tela
	m_Umax = (float)m_Window->Width - 1;
	m_Vmax = (float)m_Window->Height - 1;

	glm::mat4 matL = {
		{m_Umax, 0.0f,   0.0f, 0.0f},
		{0.0f,   m_Vmax, 0.0f, 0.0f},
		{0.0f,   0.0f,   1.0f, 0.0f},
		{0.0f,   0.0f,   0.0f, 1.0f}
	};

	// M = translação de meio pixel para mapeamento com função floor
	glm::mat4 matM = {
		{1.0f, 0.0f, 0.0f, 0.0f},
		{0.0f, 1.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 1.0f, 0.0f},
		{0.5f, 0.5f, 0.5f, 1.0f}
	};

	// J =  inversão do eixo Y para se adequar às telas do tipo 'raster'
	glm::mat4 matJ = {
		{1.0f,  0.0f, 0.0f, 0.0f},
		{0.0f, -1.0f, 0.0f, 0.0f},
		{0.0f,  0.0f, 1.0f, 0.0f},
		{0.0f,  0.0f, 0.0f, 1.0f}
	};

	// S = matriz de mapeamento de tela
	m_MappingMatrix = matM * matL * matK * matJ;
}

// ALVY RAY PASSO FINAL
// retorna se é visivel ou nao pela camera e as coordenadas da tela
bool Camera::SRU_SRT(const glm::vec3& coordSRU, glm::vec3& coordSRT) const
{
	// pNP: clip space
	glm::vec4 pNP = m_ViewProjectionMatrix * glm::vec4(coordSRU, 1.0f);

	// Pndc: divisão de todos os valores por W
	if (m_Perspective) {
		if (pNP.w <= 0.0001f || pNP.z < 0.0f) {
			return false;
		}

		pNP.x /= pNP.w;
		pNP.y /= pNP.w;
		pNP.z /= pNP.w;
		pNP.w = 1.0f;
	}
	else {
		if (pNP.z < 0.0f) {
			return false;
		}
	}

	// pNPS: concatenação de todas as transformações
	glm::vec4 pNPS = m_MappingMatrix * pNP;

	coordSRT = { std::floor(pNPS.x), std::floor(pNPS.y), pNPS.z }; // FLOOR!!!!!!!!!
	return true;
}

// RAY ALVY (vibes)
// pra aquela que precisa do alvy ray inverso
void Camera::SRT_SRU(float screenX, float screenY, glm::vec3& outOrigin, glm::vec3& outDirection) const
{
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