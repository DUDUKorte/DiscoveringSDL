#pragma once
#include <SDL3/SDL.h>
#include <Core/LeandroMath.h>
#include <string>

namespace LE {
	class MeshAsset {
	public:
		SDL_GPUBuffer* GPUBuffer = nullptr;
		uint32_t VertexCount = 0;
		std::string FilePath;
		glm::vec3 LocalMin;
		glm::vec3 LocalMax;
	};
}
