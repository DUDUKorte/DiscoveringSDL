#include "ShaderCompiler.h"

#include <SDL3/SDL.h>
#include <shaderc/shaderc.hpp>

SDL_GPUShader* LE::ShaderCompiler::CompileGLSL(SDL_GPUDevice* device, const char* source, ShaderStage stage, uint32_t numUniformBuffers, uint32_t numSamplers)
{
	shaderc_shader_kind kind;
	switch (stage) {
	case ShaderStage::Fragment:
		kind = shaderc_glsl_fragment_shader;
		break;
	case ShaderStage::Vertex:
		kind = shaderc_glsl_vertex_shader;
		break;
	}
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
	shaderInfo.stage = stage == ShaderStage::Fragment ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX; // vertex/fragment
	shaderInfo.num_uniform_buffers = numUniformBuffers;
	shaderInfo.num_samplers = numSamplers;

	return SDL_CreateGPUShader(device, &shaderInfo); //shader SDL criado com sucesso óia só q coisa legal, fizemos um compilador de shader vulkan :D
}
