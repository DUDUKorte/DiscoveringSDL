#pragma once
#include <cstdint>

struct SDL_GPUDevice;
struct SDL_GPUShader;

namespace LE {
	enum class ShaderStage {
		Vertex = 0,
		Fragment
	};

	class ShaderCompiler {
	public:
		static SDL_GPUShader* CompileGLSL(
			SDL_GPUDevice* device,
			const char* source,
			ShaderStage stage,
			uint32_t numUniformBuffers,
			uint32_t numSamplers = 0
		);
	};

}