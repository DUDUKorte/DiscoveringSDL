#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "Scene/Mesh.h"
#include "EditorApp.h"
#include "Camera.h"

// Lembra de trocar esse valor no **fragment** >>>E<<< **vertex** shader tbm se n vai crashar
#define MAX_LIGHTS 16
#include <shaderc/shaderc.hpp>

#ifndef LeandroColor
#define LeandroColor(r, g, b, a) \
	( ((uint32_t) ((a) * 255.0f + 0.5f) << 24) | \
	((uint32_t) ((b) * 255.0f + 0.5f) << 16) | \
	((uint32_t) ((g) * 255.0f + 0.5f) << 8) | \
	((uint32_t) ((r) * 255.0f + 0.5f)))
#endif

struct GPUVertex {
	glm::vec3 position;
	glm::vec3 normal;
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
struct FragmentUniformData {
	glm::vec4 baseColor;
	glm::vec4 materialProps; // x = ambient, y = diffuse, z = specular, w = n
	glm::vec4 ambientLight;
	int lightAlgorithm;
	int numLights;
	int perspective, pad1;
	GPULight lights[MAX_LIGHTS];
};

// @Mattsu TODO: Depois de fazer a triangulação das meshes tenta implementar um FastPhong (precisa ser com mesh triangulada)
// Talvez seja melhor tentar fazer o fastphong depois de tu refatorar/reescrever o fillpoly, já q ele vai mudar p krl...
enum LightAlgorithms { Constant = 0, Gouraud = 1, Phong = 2, FastPhong };

class Renderer3D {

public:
	static void InitGPU(WindowProperties* window);

	static void CreateGPUPipeline();

	static void UploadMeshToGPU(Mesh& mesh);

	static void DrawMeshGPU(Mesh& mesh, SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* renderPass);
	
	static void Init(WindowProperties* window, std::vector<MeshLight*>* lights, Camera* camera);

	static void UpdateResize();

	static std::vector<MeshLight*>* SceneLights;
	static WindowProperties* MainWindow;
	static Camera* MainCamera;
	static uint32_t DrawColor;
	static glm::vec3 AmbientLight;
	static LightAlgorithms LightAlgorithm;

	static SDL_GPUTexture* DepthTexture;
	static bool UsePerspective;
	static bool WireframeMode;

	static SDL_GPUShader* m_VertexShader;
	static SDL_GPUShader* m_FragmentShaderFill;
	static SDL_GPUShader* m_FragmentShaderWireframe;

	static SDL_GPUGraphicsPipeline* DefaultPipeline;
	static SDL_GPUGraphicsPipeline* WireframePipeline;

	// função pra compilar shader de glsl pra spir-v (binário do vulkan)
	// eu mantive essa função no .h mesmo pq o .cpp tava muito poluído
	// e já aproveita aqui pra fazer o ifdef e tal, pq aí essa função nem chega a existir
	// ent aí permite que que pessoas sem o VulkanSDK instalado possam buildar usando só o software renderer
	// td comentado aqui já
	static SDL_GPUShader* CompileGLSLToSDLShader(
		SDL_GPUDevice* device,
		const char* source,	// o shader glsl em si
		shaderc_shader_kind kind, // tipo do shader == vertex / fragment. tem MUITOS outros (inclusive isso aqui é do SDK do vulkan), mas o principal é esses dois. Provavelmente deve ser mudando isso pra fazer um shader de ray tracing ou coisa do tipo
		SDL_GPUShaderStage stage, // mesma coisa do tipo, mas pro SDL (esse sim só tem vertex e fragment)
		uint32_t numUniformBuffers) // Quantidade de uniform buffers vamos 'upar' no shader (VertexUniformData/FragmentUniformData)
									// como o bglh roda na gpu n da pra simplesmente fazer 'Shdaer(data1, data2)' tem q mandar em bytes mesmo e precisa ALINHAR AINDA, chato, mas a vida é assim
	{
		shaderc::Compiler compiler; // compiler nativo do próprio vulkan SDK (MUITO OBRIGADO VULKAN MDS DO CÉU)
		shaderc::CompileOptions options; //dã
		options.SetOptimizationLevel(shaderc_optimization_level_performance); // FPS ALTO KJASHDJKHAGHFRHJKLAWHGELRJKAW
																			  // Aqui spa dava pra fazer algo tipo #ifdef OPTIMIZATIONS e aí n usa caso esteja rodando em debug
																			  // mas sinceramente n vejo necessidade em não ligar a performance na compilação de shader
																			  // ainda mais pq nossos shader são MUITO simples (me aguerde RAY TRACING)

		shaderc::SpvCompilationResult module = compiler.CompileGlslToSpv(source, strlen(source), kind, "shader", options); // essa linha literalmente compila o shader todo, olha q delícia
		if (module.GetCompilationStatus() != shaderc_compilation_status_success) {
			SDL_Log("Erro compilando Shader: %s", module.GetErrorMessage().c_str());
			return nullptr;
		}
		// daqui pra frente é configurando o shader pro sdl conseguir usar e upar na gpu, o shader já tá compilado
		std::vector<uint32_t> spirv(module.cbegin(), module.cend());

		SDL_GPUShaderCreateInfo shaderInfo = {};
		shaderInfo.code = reinterpret_cast<const uint8_t*>(spirv.data()); // o literal código do shader compilado
		shaderInfo.code_size = spirv.size() * sizeof(uint32_t);
		shaderInfo.entrypoint = "main"; // função de entrada (ideia: colocar LeandroInit() ou LEMain() ??)
		shaderInfo.format = SDL_GPU_SHADERFORMAT_SPIRV; // avisar q é SPIRV né, se n vai crashar
		shaderInfo.stage = stage; // vertex/fragment
		shaderInfo.num_uniform_buffers = numUniformBuffers;

		return SDL_CreateGPUShader(device, &shaderInfo); //shader SDL criado com sucesso óia só q coisa legal, fizemos um compilador de shader vulkan :D
	}
};
