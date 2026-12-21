#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "GraphicsContext.h"

namespace LE {

	struct FrameBufferSpecification {
		uint32_t width, height;
		std::vector<SDL_GPUTextureFormat> ColorFormats;
		SDL_GPUTextureFormat DepthFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
	};

	class FrameBuffer {
	public:
		FrameBuffer(const FrameBufferSpecification& frameBufferSpec);
		~FrameBuffer();

		inline SDL_GPUTexture* GetColorAttachment(uint32_t index = 0) const { return m_ColorAttachments[index]; }
		inline SDL_GPUTexture* GetDepthAttachment() const { return m_DepthTexture; }
		inline uint32_t GetWidth() const { return m_Width; }
		inline uint32_t GetHeight() const { return m_Height; }

		void Resize(uint32_t width, uint32_t height);
		void Destroy();

	private:
		void Create();

	private:
		std::vector<SDL_GPUTexture*> m_ColorAttachments;
		SDL_GPUTexture* m_DepthTexture = nullptr;
		uint32_t m_Width, m_Height = 0;
		std::vector<SDL_GPUTextureFormat> m_ColorFormats;
		SDL_GPUTextureFormat m_DepthFormat;
		LE::GraphicsContext& m_GraphicsContext;
	};
}