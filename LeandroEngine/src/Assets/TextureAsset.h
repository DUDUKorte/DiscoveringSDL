#pragma once
#include <SDL3/SDL.h>
#include <Core/LeandroMath.h>
#include <string>

namespace LE {
	class TextureAsset {
	public:
		SDL_GPUTexture* GPUTexture = nullptr;
		SDL_GPUSampler* GPUSampler = nullptr;
		uint32_t Width = 0;
		uint32_t Height = 0;
		std::string FilePath;
	};
}
