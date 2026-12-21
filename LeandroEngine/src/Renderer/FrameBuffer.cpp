#include "FrameBuffer.h"
#include "Platform/Window.h"
#include "Core/Application.h"

LE::FrameBuffer::FrameBuffer(const FrameBufferSpecification& frameBufferSpec) 
	: m_GraphicsContext(LE::LeandroApplication::Get().GetContext())
{
	m_ColorFormats = frameBufferSpec.ColorFormats;
	m_DepthFormat = frameBufferSpec.DepthFormat;
	m_Width = frameBufferSpec.width;
	m_Height = frameBufferSpec.height;
	Create();
}

LE::FrameBuffer::~FrameBuffer()
{
	Destroy();
}

void LE::FrameBuffer::Create()
{
	// create color texture
	for (size_t i = 0; i < m_ColorFormats.size(); i++) {
		SDL_GPUTextureCreateInfo colorInfo = {};
		colorInfo.type = SDL_GPU_TEXTURETYPE_2D;
		colorInfo.width = m_Width;
		colorInfo.height = m_Height;
		colorInfo.layer_count_or_depth = 1;
		colorInfo.num_levels = 1;
		colorInfo.format = m_ColorFormats[i];
		colorInfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;

		m_ColorAttachments.emplace_back(SDL_CreateGPUTexture(m_GraphicsContext.GetDevice(), &colorInfo));
	}

	// Create depth texture
	if (m_DepthFormat != SDL_GPU_TEXTUREFORMAT_INVALID) {
		SDL_GPUTextureCreateInfo depthInfo = {};
		depthInfo.type = SDL_GPU_TEXTURETYPE_2D; // pq a tela é 2D, lógico
		depthInfo.width = m_Width; // tem q ser do tamanho da tela
		depthInfo.height = m_Height; // se n, n funciona né fi
		depthInfo.layer_count_or_depth = 1;
		depthInfo.num_levels = 1;
		depthInfo.format = m_DepthFormat;//SDL_GPU_TEXTUREFORMAT_D32_FLOAT; // aparentemente esse é o tipo de valor padrão q a gpu usa pro zbuffer (float de 32 bits)
		// aqui agnt fala q é pra usar a textura como zbuffer (depth stencil é tipo pincel de profundidade aka zbuffer)
		depthInfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER; 
	
		m_DepthTexture = SDL_CreateGPUTexture(m_GraphicsContext.GetDevice(), &depthInfo);
	}
}

void LE::FrameBuffer::Resize(uint32_t width, uint32_t height)
{
	if (width <= 0 || height <= 0 || width == m_Width || height == m_Height) { return; }
	Destroy();
	m_Width = width;
	m_Height = height;
	Create();
}

void LE::FrameBuffer::Destroy()
{
	for (size_t i = 0; i < m_ColorAttachments.size(); i++) {
		SDL_GPUTexture* colorTexture = m_ColorAttachments[i];
		if (colorTexture) {
			SDL_ReleaseGPUTexture(m_GraphicsContext.GetDevice(), colorTexture);
			colorTexture = nullptr;
		}
	}
	m_ColorAttachments.clear();

	if (m_DepthTexture) {
		SDL_ReleaseGPUTexture(m_GraphicsContext.GetDevice(), m_DepthTexture);
		m_DepthTexture = nullptr;
	}
}

