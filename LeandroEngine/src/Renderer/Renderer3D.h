#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "Camera.h"

#include "GraphicsContext.h"
#include "Assets/MeshAsset.h"
#include "Assets/TextureAsset.h"
#include "Scene/Components.h"
#include "FrameBuffer.h"

// Lembra de trocar esse valor no **fragment** >>>E<<< **vertex** shader tbm se n vai crashar
#define MAX_LIGHTS 16

#ifndef LeandroColor
#define LeandroColor(r, g, b, a) \
	( ((uint32_t) ((a) * 255.0f + 0.5f) << 24) | \
	((uint32_t) ((b) * 255.0f + 0.5f) << 16) | \
	((uint32_t) ((g) * 255.0f + 0.5f) << 8) | \
	((uint32_t) ((r) * 255.0f + 0.5f)))
#endif

namespace LE {
	struct GPUVertex {
		glm::vec3 position;
		glm::vec3 normal;
		glm::vec2 uv;
	};

	struct GPULight {
		glm::vec4 posAndType;
		glm::vec4 colorAndMaxDist;
	};

	struct VertexUniformData {
		glm::mat4 modelMatrix;
		glm::mat4 viewProjMatrix;
		glm::mat4 normalMatrix;
		glm::mat4 cameraMatrix;
	};

	// Uniform do Fragment Shader (Material + Luzes)
	struct MaterialData {
		glm::vec4 baseColor;
		glm::vec4 materialProps; // x = ambient, y = diffuse, z = specular, w = n
		int affectedByLights;
		int pad0 = 0;
		int pad1 = 0;
		int pad2 = 0;
	};

	struct SceneData {
		glm::vec4 ambientLight;
		glm::vec4 cameraPos;
		int numLights;
		int pad0 = 0;
		int pad1 = 0;
		int pad2 = 0;
		GPULight lights[MAX_LIGHTS];
	};

	// @Mattsu TODO: Depois de fazer a triangulação das meshes tenta implementar um FastPhong (precisa ser com mesh triangulada)
	// Talvez seja melhor tentar fazer o fastphong depois de tu refatorar/reescrever o fillpoly, já q ele vai mudar p krl...
	enum LightAlgorithms { Constant = 0, Gouraud = 1, Phong = 2, FastPhong };

	class Renderer3D {

	public:
		static void Init();
		static void Shutdown();

		static void UpdateResize();

		static void SubmitLights(const std::vector<GPULight>& lights);
		// deletar
		static void DrawMeshGPU(std::shared_ptr<MeshAsset> mesh, glm::mat4 modelMatrix, MaterialComponent material);
	
		// DEBUG
		static void DrawDebugLine(const glm::vec3& from, const glm::vec3& to, const glm::vec4& color);

		// Ciclo de desenho 3D dentro de um frame
		static void BeginScene(Camera* camera, const glm::vec3& clearColor, LE::FrameBuffer* target);
		static void EndScene();
		
		static void UploadMeshToGPU(std::shared_ptr<MeshAsset> mesh, std::vector<GPUVertex> gpuVertices);
		static void UploadTextureToGPU(std::shared_ptr<TextureAsset> texture, const void* pixels, uint32_t width, uint32_t height);
		static void ReleaseMeshGPU(std::shared_ptr<MeshAsset> mesh);
	
	private:
		static void CreateGPUPipeline();
		static void CreateDebugPipeline();
		static void EnsureDebugBufferCapacity(size_t vertexCount);
		static void FlushDebugLines();
	
	public:
		static Camera* MainCamera;
		static glm::vec3 AmbientLight;
		static LightAlgorithms LightAlgorithm;

		static std::shared_ptr<TextureAsset> s_WhiteTexture;
		static bool UsePerspective;
		static bool WireframeMode;

		static SDL_GPUShader* m_VertexShader;
		static SDL_GPUShader* m_FragmentShaderFill;
		static SDL_GPUShader* m_FragmentShaderWireframe;

		static SDL_GPUGraphicsPipeline* DefaultPipeline;
		static SDL_GPUGraphicsPipeline* WireframePipeline;

		static GraphicsContext* s_GraphicsContext;
		static SDL_GPURenderPass* s_RenderPass;
	
		static bool DebugDrawEnabled;

	private:
		struct DebugLineVertex {
			glm::vec3 Position;
			glm::vec4 Color;
		};

		static FrameBuffer* s_CurrentTarget;
		static SDL_GPUShader* m_DebugVertexShader;
		static SDL_GPUShader* m_DebugFragmentShader;
		static SDL_GPUGraphicsPipeline* s_DebugPipeline;
		static SDL_GPUBuffer* s_DebugVertexBuffer;
		static SDL_GPUTransferBuffer* s_DebugTransferBuffer;
		static size_t s_DebugCapacityVertices;
		static std::vector<DebugLineVertex> s_DebugLines;
	};
}
