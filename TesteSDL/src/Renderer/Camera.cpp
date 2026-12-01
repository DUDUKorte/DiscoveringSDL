#include "Camera.h"

Camera::Camera(float near, float far, float FOV, bool perspective, const WindowProperties& window)
	: m_Near(near), m_Far(far), m_FOV(FOV), m_Perspective(perspective), m_Window(window)
{
	// A = translação do VRP ao centro
	glm::mat4 matA = {
		{1.0f, 0.0f, 0.0f, 0.0f},
		{0.0f, 1.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 1.0f, 0.0f},
		{-(GetPos()),      1.0f}
	};

	// B = transformação de coordenadas do mundo para espaço da câmera
	glm::vec3 Y = { 0.0f, -1.0f, 0.0f };

	glm::vec3 N = glm::normalize(GetForward());
	glm::vec3 V = glm::normalize(Y - glm::dot(Y, N) * N);
	glm::vec3 U = glm::normalize(glm::cross(N, V));

	glm::mat4 matB = {
		{U.x,  V.x,  N.x,  0.0f},
		{U.y,  V.y,  N.y,  0.0f},
		{U.z,  V.z,  N.z,  0.0f},
		{0.0f, 0.0f, 0.0f, 1.0f}
	};

	// D = escala para converter a pirâmide de visão da câmera em um tronco de pirâmide
	m_Sv = m_dp * glm::tan(glm::radians(FOV/2.0f));
	m_Su = m_Sv * ((float)window.Width / window.Height);

	glm::mat4 matD(1.0f);
	if (perspective) {
		matD = {
			{m_dp/(m_Su*far), 0.0f,            0.0f,     0.0f},
			{0.0f,            m_dp/(m_Sv*far), 0.0f,     0.0f},
			{0.0f,            0.0f,            1.0f/far, 0.0f},
			{0.0f,            0.0f,            0.0f,     1.0f}
		};
	}
	else {
		matD = {
			{1/m_Su, 0.0f,   0.0f,     0.0f},
			{0.0f,   1/m_Sv, 0.0f,     0.0f},
			{0.0f,   0.0f,   1.0f/far, 0.0f},
			{0.0f,   0.0f,   0.0f,     1.0f}
		};
	}

	// P = matriz de perspectiva
	glm::mat4 matP(1.0f);
	if (perspective) {
		matP = {
			{1.0f, 0.0f, 0.0f,                        0.0f},
			{0.0f, 1.0f, 0.0f,                        0.0f},
			{0.0f, 0.0f, far / (far - near),   0.0f},
			{0.0f, 0.0f, -near / (far - near), 1.0f}
		};
	}

	// projectionMatrix
	m_ViewMatrix = matB * matA;
	m_ProjectionMatrix = matP * matD;
	m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;

	// K = escala e translação de 0,5 para normalizar X, Y e Z
	glm::mat4 matK = {
		{0.5f, 0.0f, 0.0f, 0.0f},
		{0.0f, 0.5f, 0.0f, 0.0f},
		{0.0f, 0.0f, 1.0f, 0.0f},
		{0.5f, 0.5f, 0.0f, 1.0f}
	};

	// L = escala e translação para resolução da tela
	m_Umax = window.Width - 1;
	m_Vmax = window.Height - 1;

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

const glm::vec3 Camera::GetForward()
{
	glm::vec3 forward = {0.0f, 0.0f, 1.0f};
	forward = glm::rotateX(forward, glm::radians(m_CameraRot.x));
	forward = glm::rotateY(forward, glm::radians(m_CameraRot.y));

	return forward;
}

void Camera::RecalculateViewMatrix()
{
	// A = translação do VRP ao centro
	glm::mat4 matA = {
		{1.0f, 0.0f, 0.0f, 0.0f},
		{0.0f, 1.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 1.0f, 0.0f},
		{-(GetPos()),      1.0f}
	};

	// B = transformação de coordenadas do mundo para espaço da câmera
	glm::vec3 Y = { 0.0f, -1.0f, 0.0f };

	glm::vec3 N = glm::normalize(GetForward());
	glm::vec3 V = glm::normalize(Y - glm::dot(Y, N) * N);
	glm::vec3 U = glm::normalize(glm::cross(N, V));

	glm::mat4 matB = {
		{U.x,  V.x,  N.x,  0.0f},
		{U.y,  V.y,  N.y,  0.0f},
		{U.z,  V.z,  N.z,  0.0f},
		{0.0f, 0.0f, 0.0f, 1.0f}
	};

	m_ViewMatrix = matB * matA;
	m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
}