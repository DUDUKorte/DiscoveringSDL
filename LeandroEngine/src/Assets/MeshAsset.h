#pragma once
#include <SDL3/SDL.h>
#include <Core/LeandroMath.h>
#include <string>
#include <memory>
#include "TextureAsset.h"

namespace LE {
	struct SubMesh {
		uint32_t FirstVertex = 0;
		uint32_t VertexCount = 0;
		std::shared_ptr<TextureAsset> Texture = nullptr;
		std::string Name = "Null";
	};

	class MeshAsset {
	public:
		SDL_GPUBuffer* GPUBuffer = nullptr;
		uint32_t VertexCount = 0;
		std::string FilePath;
		glm::vec3 LocalMin;
		glm::vec3 LocalMax;
		std::vector<SubMesh> SubMeshes;
		std::shared_ptr<TextureAsset> Texture = nullptr;
	};
}
