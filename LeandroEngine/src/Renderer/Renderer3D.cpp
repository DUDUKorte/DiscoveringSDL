#include "Renderer3D.h"

#include <algorithm>
#include <cmath>
#include <imgui.h>
#include "Core/LeandroMath.h"
#include "Core/Log.h"
#include <Renderer/ShaderCompiler.h>
#include <Core/Application.h>
#include <memory>
#include <cstddef>
#include <vector>
#include <cstring>

namespace LE {
	//SDL_GPUTexture* Renderer3D::DepthTexture = nullptr;
	std::shared_ptr<TextureAsset> Renderer3D::s_WhiteTexture = nullptr;

	glm::vec3 Renderer3D::AmbientLight = { 0.2f, 0.2f, 0.2f };
	LightAlgorithms Renderer3D::LightAlgorithm = Constant;

	Camera* Renderer3D::MainCamera = nullptr;

	SDL_GPUShader* Renderer3D::m_VertexShader = nullptr;
	SDL_GPUShader* Renderer3D::m_FragmentShaderFill = nullptr;
	SDL_GPUShader* Renderer3D::m_FragmentShaderWireframe = nullptr;

	bool Renderer3D::WireframeMode = false;
	bool Renderer3D::UsePerspective = true;
	SDL_GPUGraphicsPipeline* Renderer3D::DefaultPipeline = nullptr;
	SDL_GPUGraphicsPipeline* Renderer3D::WireframePipeline = nullptr;

	GraphicsContext* Renderer3D::s_GraphicsContext = nullptr;
	SDL_GPURenderPass* Renderer3D::s_RenderPass = nullptr;

	// debug
	bool Renderer3D::DebugDrawEnabled = true;
	FrameBuffer* Renderer3D::s_CurrentTarget = nullptr;
	SDL_GPUShader* Renderer3D::m_DebugVertexShader = nullptr;
	SDL_GPUShader* Renderer3D::m_DebugFragmentShader = nullptr;
	SDL_GPUGraphicsPipeline* Renderer3D::s_DebugPipeline = nullptr;
	SDL_GPUBuffer* Renderer3D::s_DebugVertexBuffer = nullptr;
	SDL_GPUTransferBuffer* Renderer3D::s_DebugTransferBuffer = nullptr;
	size_t Renderer3D::s_DebugCapacityVertices = 0;
	std::vector<Renderer3D::DebugLineVertex> Renderer3D::s_DebugLines;

	const char* vertexShaderSource = R"(
	#version 450

	layout(location = 0) in vec3 inPosition;
	layout(location = 1) in vec3 inNormal;
	layout(location = 2) in vec2 inTexCoord;

	layout(location = 0) out vec3 fragWorldPos;
	layout(location = 1) out vec3 fragNormal;
	layout(location = 2) out vec2 fragTexCoord;

	layout(set = 1, binding = 0) uniform VertexUniforms {
		mat4 modelMatrix;
		mat4 viewProjMatrix;
		mat4 normalMatrix;
		mat4 cameraMatrix;
	} ubo;

	void main() {
		vec4 worldPos = ubo.modelMatrix * vec4(inPosition, 1.0);
		fragWorldPos = worldPos.xyz;
		fragNormal = normalize(mat3(ubo.normalMatrix) * inNormal);
		fragTexCoord = inTexCoord;
		gl_Position = ubo.viewProjMatrix * worldPos;
	}
	)";

	const char* fragmentShaderSource = R"(
	#version 450

	layout(location = 0) in vec3 fragWorldPos;
	layout(location = 1) in vec3 fragNormal;
	layout(location = 2) in vec2 fragTexCoord;

	layout(location = 0) out vec4 outColor;

	struct GPULight {
		vec4 posAndType;      // xyz = position, w = 0.0 (Directional) ou 1.0 (Point)
		vec4 colorAndMaxDist; // rgb = color * intensity, w = maxDistance
	};

	layout(set = 2, binding = 0) uniform sampler2D uAlbedoMap;

	layout(set = 3, binding = 0) uniform MaterialUniforms {
		vec4 baseColor;     // rgb = tint/cor base, a = alpha
		vec4 materialProps; // x = ambient, y = diffuse, z = specular, w = shininess
		int affectedByLights;
		int pad0;
		int pad1;
		int pad2;
	} matUbo;

	layout(set = 3, binding = 1) uniform SceneUniforms {
		vec4 ambientLight;  // rgb = cor ambiente
		vec4 cameraPos;     // xyz = posição da câmera no mundo
		int numLights;
		int pad0;
		int pad1;
		int pad2;
		GPULight lights[16];
	} sceneUbo;

	vec3 EvaluateBlinnPhong(vec3 normal, vec3 worldPos, vec3 albedo) {
		vec3 N = normalize(normal);
		vec3 V = normalize(sceneUbo.cameraPos.xyz - worldPos);

		vec3 ambient = sceneUbo.ambientLight.rgb * matUbo.materialProps.x * albedo;
		vec3 diffuse = vec3(0.0);
		vec3 specular = vec3(0.0);

		for (int i = 0; i < sceneUbo.numLights; i++) {
			vec3 lightPos = sceneUbo.lights[i].posAndType.xyz;
			float isPoint = sceneUbo.lights[i].posAndType.w;
			vec3 lightColor = sceneUbo.lights[i].colorAndMaxDist.rgb;
			float maxDist = sceneUbo.lights[i].colorAndMaxDist.w;

			vec3 toLight = lightPos - worldPos;
			float dist = length(toLight);
			float attenuation = 1.0;

			if (isPoint > 0.5) {
				if (dist > maxDist) continue;
				float factor = 1.0 - clamp(dist / maxDist, 0.0, 1.0);
				attenuation = factor * factor;
			}

			vec3 L = (dist > 0.0001) ? (toLight / dist) : vec3(0.0, 1.0, 0.0);
			float diff = max(dot(N, L), 0.0);
			diffuse += diff * lightColor * matUbo.materialProps.y * albedo * attenuation;

			if (diff > 0.0) {
				vec3 H = normalize(L + V);
				float spec = pow(max(dot(N, H), 0.0), max(matUbo.materialProps.w, 1.0));
				specular += spec * lightColor * matUbo.materialProps.z * attenuation;
			}
		}

		return clamp(ambient + diffuse + specular, 0.0, 1.0);
	}

	void main() {
		vec4 texSample = texture(uAlbedoMap, fragTexCoord);
		float alpha = texSample.a * matUbo.baseColor.a;

		// Descarta pixels transparentes (folhas, grades, cabelo com alpha cutout)
		if (alpha < 0.1) {
			discard;
		}

		vec3 albedo = texSample.rgb * matUbo.baseColor.rgb;

		if (matUbo.affectedByLights == 0) {
			outColor = vec4(albedo, alpha);
			return;
		}

		vec3 finalColor = EvaluateBlinnPhong(fragNormal, fragWorldPos, albedo);
		outColor = vec4(finalColor, alpha);
	}

	)";


	const char* fragmentShaderWireframeSource = R"(
	#version 450

	layout(location = 0) in vec3 fragWorldPos;
	layout(location = 1) in vec3 fragNormal;
	layout(location = 2) in vec2 fragTexCoord;

	layout(location = 0) out vec4 outColor;

	void main() {
		outColor = vec4(0.0, 0.0, 1.0, 1.0);
	}
	)";


	// debug
	const char* debugVertexShaderSource = R"(
	#version 450
	layout(location = 0) in vec3 inPosition;
	layout(location = 1) in vec4 inColor;

	layout(set = 1, binding = 0) uniform DebugVertexUniforms {
		mat4 viewProjMatrix;
	} ubo;

	layout(location = 0) out vec4 fragColor;

	void main() {
		vec4 clipPos = ubo.viewProjMatrix * vec4(inPosition, 1.0);
		// Em perspectiveRH_ZO (Z em [0, 1]), puxa levemente pra perto pra evitar Z-fighting na superfície da mesh
		if (clipPos.w > 0.0) {
			clipPos.z = max(clipPos.z - 0.0005 * clipPos.w, 0.0);
		}
		gl_Position = clipPos;
		fragColor = inColor;
	}
	)";

	const char* debugFragmentShaderSource = R"(
	#version 450
	layout(location = 0) in vec4 fragColor;
	layout(location = 0) out vec4 outColor;

	void main() {
		outColor = fragColor;
	}
	)";

	// Inicializa o renderer de Hardware
	// tudo comentado aqui já
	void Renderer3D::Init()
	{
		s_GraphicsContext = &LeandroApplication::Get().GetContext();
		MainCamera = nullptr;

		// SHader compilation
		// Da uma olhada nos coméntários da própria função do CompileGLSLToSDLShader (tá no .h)
		m_VertexShader = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), vertexShaderSource, ShaderStage::Vertex, 1);
		m_FragmentShaderFill = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), fragmentShaderSource, ShaderStage::Fragment, 2, 1);
		m_FragmentShaderWireframe = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), fragmentShaderWireframeSource, ShaderStage::Fragment, 0);

		CreateGPUPipeline();

		// criar textura branca padrão
		uint8_t whitePixel[4] = { 255, 255, 255, 255 };
		s_WhiteTexture = std::make_shared<TextureAsset>();
		UploadTextureToGPU(s_WhiteTexture, whitePixel, 1, 1);

		// debug
		m_DebugVertexShader = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), debugVertexShaderSource, ShaderStage::Vertex, 1);
		m_DebugFragmentShader = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), debugFragmentShaderSource, ShaderStage::Fragment, 0);
		CreateDebugPipeline();
	}


	// Cria/Recria a pipeline da GPU
	// Tirei do init pra poder trocar entre render normal e wireframe
	// td comentado aqui já
	void Renderer3D::CreateGPUPipeline()
	{
		// Layout dos Vértices (GPUVertex: vec3 pos + vec3 normal)
		SDL_GPUVertexBufferDescription vertexBufferDesc = {}; // isso aqui 'ensina' pra gpu como ler o GPUBuffer q mandamos a cada Mesh em UploadMeshToGPU()
		vertexBufferDesc.slot = 0;
		vertexBufferDesc.pitch = sizeof(GPUVertex); // tamanho de cada vértice, é isso aqui q vai pro in do shader
		vertexBufferDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

		// Aqui agnt 'ensina' pra gpu como ler cada vértice pq n é só putaria nessa vram nn
		// principalmente pq tem a pos e o normal no vertex né
		SDL_GPUVertexAttribute vertexAttributes[3] = {}; // tamanho 2 pq tem 2 variáveis na struct (dã)
		// position
		vertexAttributes[0].location = 0; // lembra disso pq é como vamo pega o valor lá dentro do shader (location = x)
		vertexAttributes[0].buffer_slot = 0;
		vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; // formato 3 flaots (float, float, float) -> isso mesmo, um vec3 :o
		vertexAttributes[0].offset = offsetof(GPUVertex, position); // offset né (engraçado q no arquivo original tem literalmente um 'if cplusplus: else: ' p separar c de c++ akjlhjdkfkjsdhfj)

		// normal
		vertexAttributes[1].location = 1;
		vertexAttributes[1].buffer_slot = 0;
		vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
		vertexAttributes[1].offset = offsetof(GPUVertex, normal);

		// uv
		vertexAttributes[2].location = 2;
		vertexAttributes[2].buffer_slot = 0;
		vertexAttributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
		vertexAttributes[2].offset = offsetof(GPUVertex, uv);

		//Aí se quiser adicionar mais atributos é aqui pra baixo né, aí vai colocando vertexAttributes[i+1] (NÃO ESQUECE O LOCATION) (NEM O OFFSET)

		// Target de Cor e Depth Stencil
		SDL_GPUColorTargetDescription colorTargetDesc = {};
		//colorTargetDesc.format = SDL_GetGPUSwapchainTextureFormat(s_GraphicsContext->GetDevice(), (SDL_Window*)s_GraphicsContext->GetWindow()->GetBackendWindow());
		colorTargetDesc.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

		// Aqui começa a criar o pipeline pra GPU usar
		//Me veio um pensamento agora: pra desenhar o outline agnt faz OUTRA pipeline? ou tenta modificar essa? pode isso?
		//TODO Testar modificar/criar a pipeline em runtime com o Mesh->GetOutline(); // talvez verificar o outline ANTES de começar o renderpass?
		// e aí sim recriar a pipeline? n sei, tem q testar dps
		SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};
		pipelineInfo.vertex_shader = m_VertexShader;
		pipelineInfo.fragment_shader = m_FragmentShaderFill;
		pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST; // manda ela usar triângulos pra desenhar, então obrigatoriamente todas as meshes precisam estar trianguladas
		// se n ele vai comer mais/menos vértices mandando pro vertexShader e o desenho simplesmente quebra (ou n desenha)

		pipelineInfo.vertex_input_state.vertex_buffer_descriptions = &vertexBufferDesc;
		pipelineInfo.vertex_input_state.num_vertex_buffers = 1; // acho difícil agnt ter mais de 1 vertex buffer
		pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;
		pipelineInfo.vertex_input_state.num_vertex_attributes = 3; // Lembra de mudar aqui tbm se for adicioanr mais atributos no vertexShader!!!!!!

		pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL; // Preenche os triângulos, na teoria seria só mudar isso aqui pra fazer o outline (SDL_GPU_FILLMODE_LINE)
		pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK; // Backface CUlling meio q 'automático' com o zbuffer q vamos passar

		// Z-Buffer ==> agnt 'binda' o DepthBuffer a cada frame lá no update and render quando começa o RenderPass
		pipelineInfo.depth_stencil_state.enable_depth_test = true; // usar/ler zbuffer = sim
		pipelineInfo.depth_stencil_state.enable_depth_write = true; // escrever/salvar zbuffer = tbm
		pipelineInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL; // Z atual <= Z lido = sobrescrever o Z lido

		pipelineInfo.target_info.color_target_descriptions = &colorTargetDesc;
		pipelineInfo.target_info.num_color_targets = 1;
		pipelineInfo.target_info.has_depth_stencil_target = true;
		pipelineInfo.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

		Renderer3D::DefaultPipeline = SDL_CreateGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), &pipelineInfo);
		// Cria a pipeline de wireframe
		pipelineInfo.fragment_shader = m_FragmentShaderWireframe;
		pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_LINE;
		pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
		Renderer3D::WireframePipeline = SDL_CreateGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), &pipelineInfo);
	}

	void Renderer3D::Shutdown()
	{
		//SDL_ReleaseGPUTexture(s_GraphicsContext->GetDevice(), DepthTexture);
		SDL_ReleaseGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), WireframePipeline);
		SDL_ReleaseGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), DefaultPipeline);
		SDL_ReleaseGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), s_DebugPipeline);
		SDL_ReleaseGPUTransferBuffer(s_GraphicsContext->GetDevice(), s_DebugTransferBuffer);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_FragmentShaderFill);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_FragmentShaderWireframe);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_VertexShader);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_DebugVertexShader);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_DebugFragmentShader);
		SDL_ReleaseGPUBuffer(s_GraphicsContext->GetDevice(), s_DebugVertexBuffer);
		
		s_DebugLines.clear();
		s_DebugCapacityVertices = 0;
	}

	// Faz upload dos vértices da mesh pra GPU
	// PRECISA fazer isso pra funcionar o renderer Hardware
	// Tudo comentado aqui já
	void Renderer3D::UploadMeshToGPU(std::shared_ptr<MeshAsset> mesh, std::vector<GPUVertex> gpuVertices)
	{
		mesh->VertexCount = static_cast<uint32_t>(gpuVertices.size());
		uint32_t byteSize = mesh->VertexCount * sizeof(GPUVertex);

		SDL_GPUBufferCreateInfo bufInfo = {};
		bufInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
		bufInfo.size = byteSize;
		mesh->GPUBuffer = SDL_CreateGPUBuffer(s_GraphicsContext->GetDevice(), &bufInfo);

		// cria transfer buffer
		// aqui é tipo um buffer q fica em uma memória compartilahda entre a cpu e gpu
		SDL_GPUTransferBufferCreateInfo transInfo = {};
		transInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		transInfo.size = byteSize;
		SDL_GPUTransferBuffer* transferBuffer = SDL_CreateGPUTransferBuffer(s_GraphicsContext->GetDevice(), &transInfo);
		// esse é um ponteiro pra memória compartilhada
		void* mapPtr = SDL_MapGPUTransferBuffer(s_GraphicsContext->GetDevice(), transferBuffer, false);
		memcpy(mapPtr, gpuVertices.data(), byteSize); // aqui todas as vértices são copiadas pra essa memória compartilogada
		SDL_UnmapGPUTransferBuffer(s_GraphicsContext->GetDevice(), transferBuffer); // aqui o ponteiro p essa memória é fechado
		// só q ainda tá 'jogado' na memória compartilhada, no transfer buffer, n tá dentro da vram (GPU BUffer)

		// copy pass pra gpu : copia os conteúdos q ainda tão no transfer buffer pro GPUBuffer (Vram) de fato
		// aí a gpu vai saber q aqls dados são os vértices da mesh
		SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(s_GraphicsContext->GetDevice()); // usa o command buffer pq vai fazer isso tudo só no submit
		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
		// origem (transferbuffer)
		SDL_GPUTransferBufferLocation srcLoc;
		srcLoc.transfer_buffer = transferBuffer;
		srcLoc.offset = 0;
		//destino o GPU Buffer mesmo
		SDL_GPUBufferRegion dstReg;
		dstReg.buffer = mesh->GPUBuffer;
		dstReg.offset = 0;
		dstReg.size = byteSize;

		SDL_UploadToGPUBuffer(copyPass, &srcLoc, &dstReg, false); // aqui sim 'manda' p vram (escreve no commandbuffer na vdd)
		SDL_EndGPUCopyPass(copyPass);
		SDL_SubmitGPUCommandBuffer(commandBuffer); // AQUI SIM ele roda os comando q agnt fez (basicamente só o copypass)

		SDL_ReleaseGPUTransferBuffer(s_GraphicsContext->GetDevice(), transferBuffer); // libera a memória compartilhada pq n vai mais usar
	}

	void Renderer3D::UploadTextureToGPU(std::shared_ptr<TextureAsset> texture, const void* pixels, uint32_t width, uint32_t height)
	{
		if (!texture || !pixels || width == 0 || height == 0) { return; }
		texture->Width = width;
		texture->Height = height;

		SDL_GPUTextureCreateInfo texInfo = {};
		texInfo.type = SDL_GPU_TEXTURETYPE_2D;
		texInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
		texInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
		texInfo.width = width;
		texInfo.height = height;
		texInfo.layer_count_or_depth = 1;
		texInfo.num_levels = 1;

		texture->GPUTexture = SDL_CreateGPUTexture(s_GraphicsContext->GetDevice(), &texInfo);

		SDL_GPUSamplerCreateInfo samplerInfo = {};
		samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
		samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
		samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;

		texture->GPUSampler = SDL_CreateGPUSampler(s_GraphicsContext->GetDevice(), &samplerInfo);

		// transfer buffer
		SDL_GPUTransferBufferCreateInfo transInfo = {};
		transInfo.size = width * height * 4;
		transInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		
		SDL_GPUTransferBuffer* transBuf = SDL_CreateGPUTransferBuffer(s_GraphicsContext->GetDevice(), &transInfo);
		
		void* mapPtr = SDL_MapGPUTransferBuffer(s_GraphicsContext->GetDevice(), transBuf, false);
		std::memcpy(mapPtr, pixels, width * height * 4);
		SDL_UnmapGPUTransferBuffer(s_GraphicsContext->GetDevice(), transBuf);

		SDL_GPUTextureTransferInfo transferInfo = {};
		transferInfo.transfer_buffer = transBuf;
		transferInfo.offset = 0;
		
		SDL_GPUTextureRegion texRegion = {};
		texRegion.texture = texture->GPUTexture;
		texRegion.w = width;
		texRegion.h = height;
		texRegion.d = 1;

		SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(s_GraphicsContext->GetDevice());
		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_UploadToGPUTexture(copyPass, &transferInfo, &texRegion, false);
		SDL_EndGPUCopyPass(copyPass);
		SDL_SubmitGPUCommandBuffer(commandBuffer);

		SDL_ReleaseGPUTransferBuffer(s_GraphicsContext->GetDevice(), transBuf);
	}

	void Renderer3D::ReleaseMeshGPU(std::shared_ptr<MeshAsset> mesh)
	{
		SDL_ReleaseGPUBuffer(s_GraphicsContext->GetDevice(), mesh->GPUBuffer);
		mesh->GPUBuffer = nullptr;
	}

	void Renderer3D::SubmitLights(const std::vector<GPULight>& lights) {
		SceneData fragUBO = {};
		fragUBO.ambientLight = glm::vec4(AmbientLight, 1.0f);
		fragUBO.cameraPos = { MainCamera->GetPos(), 0.0f };

		int count = std::min(static_cast<int>(lights.size()), MAX_LIGHTS);
		fragUBO.numLights = count;
		for (int i = 0; i < count; i++) {
			fragUBO.lights[i] = lights[i];
		}

		SDL_PushGPUFragmentUniformData(s_GraphicsContext->GetCommandBuffer(), 1, &fragUBO, sizeof(SceneData));
	}

	// é
	void Renderer3D::DrawMeshGPU(std::shared_ptr<MeshAsset> mesh, glm::mat4 modelMatrix, MaterialComponent mat)
	{
		if (Renderer3D::WireframeMode) {
			SDL_BindGPUGraphicsPipeline(s_RenderPass, WireframePipeline);
		}

		// mapeando coordenadas de tela
		VertexUniformData vertUbo = {};
		vertUbo.modelMatrix = modelMatrix; // mat4 com as transformações da mesh
		vertUbo.normalMatrix = glm::transpose(glm::inverse(vertUbo.modelMatrix)); // conserta os normais se tiver escalonado não uniformemente

		vertUbo.viewProjMatrix = MainCamera->GetViewProjectionMatrix();

		// dados de material
		MaterialData fragUbo = {};
		fragUbo.affectedByLights = mat.AffectedByLights ? 1 : 0;
		fragUbo.baseColor = glm::vec4(mat.BaseColor, 1.0f);
		fragUbo.materialProps = glm::vec4(mat.Ambient, mat.Diffuse, mat.Specular, mat.Shininess);

		// binda os valores em vertex shader e fragment shader
		SDL_PushGPUVertexUniformData(s_GraphicsContext->GetCommandBuffer(), 0, &vertUbo, sizeof(VertexUniformData));
		//SDL_PushGPUVertexUniformData(s_GraphicsContext->GetCommandBuffer(), 1, &fragUbo, sizeof(FragmentUniformData));
		SDL_PushGPUFragmentUniformData(s_GraphicsContext->GetCommandBuffer(), 0, &fragUbo, sizeof(MaterialData));

		// faz o Bind do vertex buffer da mesh e desenha
		SDL_GPUBufferBinding binding = {};
		binding.buffer = mesh->GPUBuffer; // aql buffer lá q tem todas os GPUVertex da mesh
		binding.offset = 0;
		// faz o bind né:	    (renderPass,slot, binding , qtd);
		SDL_BindGPUVertexBuffers(s_RenderPass, 0, &binding, 1);

		/// texuraaaaa
		for (size_t i = 0; i < mesh->SubMeshes.size(); i++) {
			const SubMesh& sub = mesh->SubMeshes[i];

			std::shared_ptr<TextureAsset> tex;
			if (mat.MaterialOverride) {
				tex = mat.TextureOverrides[i] ? mat.TextureOverrides[i] : s_WhiteTexture;
			}
			else {
				tex = (sub.Texture && sub.Texture->GPUTexture) ? sub.Texture : s_WhiteTexture;
			}

			SDL_GPUTextureSamplerBinding texBinding = { tex->GPUTexture, tex->GPUSampler };
			SDL_BindGPUFragmentSamplers(s_RenderPass, 0, &texBinding, 1);

			SDL_DrawGPUPrimitives(s_RenderPass, sub.VertexCount, 1, sub.FirstVertex, 0);
		}
	}

	void Renderer3D::BeginScene(Camera* camera, const glm::vec3& clearColor, LE::FrameBuffer* target)
	{
		MainCamera = camera;
		if (!target) { return; }

		// limpa a tela com bgColor
		SDL_GPUColorTargetInfo colorTarget = {};
		colorTarget.texture = target->GetColorAttachment(0);
		colorTarget.clear_color = { clearColor.x, clearColor.y, clearColor.z, 1.0f };
		colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
		colorTarget.store_op = SDL_GPU_STOREOP_STORE;

		// limpa o zbuffer
		SDL_GPUDepthStencilTargetInfo depthTarget = {};
		depthTarget.texture = target->GetDepthAttachment();
		depthTarget.clear_depth = 1.0f;
		depthTarget.load_op = SDL_GPU_LOADOP_CLEAR;
		depthTarget.store_op = SDL_GPU_STOREOP_STORE;
		depthTarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
		depthTarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

		// abre o renderPass, vincula o pipelline e aí desenha oq quiser (no caso, as meshes)
		s_RenderPass = SDL_BeginGPURenderPass(s_GraphicsContext->GetCommandBuffer(), &colorTarget, 1, target->GetDepthAttachment() ? &depthTarget : nullptr);
		SDL_BindGPUGraphicsPipeline(s_RenderPass, Renderer3D::DefaultPipeline);
	}

	void Renderer3D::EndScene()
	{
		// SEMPRE Fechar o render pass 3D aqui
		if (s_RenderPass) {
			SDL_EndGPURenderPass(s_RenderPass);
			s_RenderPass = nullptr;
		}
		FlushDebugLines();
		s_CurrentTarget = nullptr;
	}


	void Renderer3D::UpdateResize() {

	}

	// debug

	void Renderer3D::CreateDebugPipeline()
	{
		if (!m_DebugVertexShader || !m_DebugFragmentShader) { return; }

		SDL_GPUVertexBufferDescription vbDesc = {};
		vbDesc.slot = 0;
		vbDesc.pitch = sizeof(DebugLineVertex);
		vbDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

		SDL_GPUVertexAttribute attrs[2] = {};
		attrs[0].location = 0;
		attrs[0].buffer_slot = 0;
		attrs[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
		attrs[0].offset = static_cast<Uint32>(offsetof(DebugLineVertex, Position));

		attrs[1].location = 1;
		attrs[1].buffer_slot = 0;
		attrs[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
		attrs[1].offset = static_cast<Uint32>(offsetof(DebugLineVertex, Color));

		SDL_GPUColorTargetDescription colorTargetDesc = {};
		colorTargetDesc.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
		colorTargetDesc.blend_state.enable_blend = true;
		colorTargetDesc.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
		colorTargetDesc.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		colorTargetDesc.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
		colorTargetDesc.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
		colorTargetDesc.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		colorTargetDesc.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

		SDL_GPUGraphicsPipelineCreateInfo pipeInfo = {};
		pipeInfo.vertex_shader = m_DebugVertexShader;
		pipeInfo.fragment_shader = m_DebugFragmentShader;
		pipeInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_LINELIST;

		pipeInfo.vertex_input_state.vertex_buffer_descriptions = &vbDesc;
		pipeInfo.vertex_input_state.num_vertex_buffers = 1;
		pipeInfo.vertex_input_state.vertex_attributes = attrs;
		pipeInfo.vertex_input_state.num_vertex_attributes = 2;

		pipeInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
		pipeInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;

		pipeInfo.depth_stencil_state.enable_depth_test = true;
		pipeInfo.depth_stencil_state.enable_depth_write = false;
		pipeInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;

		pipeInfo.target_info.color_target_descriptions = &colorTargetDesc;
		pipeInfo.target_info.num_color_targets = 1;
		pipeInfo.target_info.has_depth_stencil_target = true;
		pipeInfo.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

		s_DebugPipeline = SDL_CreateGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), &pipeInfo);
		EnsureDebugBufferCapacity(4096);
	}

	void Renderer3D::EnsureDebugBufferCapacity(size_t vertexCount)
	{
		SDL_GPUDevice* device = s_GraphicsContext->GetDevice();
		if (vertexCount <= s_DebugCapacityVertices) { return; }

		size_t newCapacity = std::max<size_t>(4096, s_DebugCapacityVertices * 2);
		while (newCapacity < vertexCount) {
			newCapacity *= 2;
		}

		if (s_DebugVertexBuffer) SDL_ReleaseGPUBuffer(device, s_DebugVertexBuffer);
		if (s_DebugTransferBuffer) SDL_ReleaseGPUTransferBuffer(device, s_DebugTransferBuffer);

		const Uint32 byteSize = static_cast<Uint32>(newCapacity * sizeof(DebugLineVertex));

		SDL_GPUBufferCreateInfo vbInfo = {};
		vbInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
		vbInfo.size = byteSize;
		s_DebugVertexBuffer = SDL_CreateGPUBuffer(device, &vbInfo);

		SDL_GPUTransferBufferCreateInfo tbInfo = {};
		tbInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		tbInfo.size = byteSize;
		s_DebugTransferBuffer = SDL_CreateGPUTransferBuffer(device, &tbInfo);

		s_DebugCapacityVertices = newCapacity;
	}

	void Renderer3D::DrawDebugLine(const glm::vec3& from, const glm::vec3& to, const glm::vec4& color)
	{
		if (!DebugDrawEnabled) { return; }
		s_DebugLines.push_back({ from, color });
		s_DebugLines.push_back({ to, color });
	}

	void Renderer3D::FlushDebugLines()
	{
		if (!DebugDrawEnabled || !s_GraphicsContext || !MainCamera || !s_CurrentTarget || !s_DebugPipeline || s_DebugLines.empty()) {
			s_DebugLines.clear();
			return;
		}

		SDL_GPUDevice* device = s_GraphicsContext->GetDevice();
		SDL_GPUCommandBuffer* cmdBuf = s_GraphicsContext->GetCommandBuffer();
		if (!device || !cmdBuf) {
			s_DebugLines.clear();
			return;
		}

		EnsureDebugBufferCapacity(s_DebugLines.size());
		if (!s_DebugVertexBuffer || !s_DebugTransferBuffer) {
			s_DebugLines.clear();
			return;
		}

		const Uint32 vertexCount = static_cast<Uint32>(s_DebugLines.size());
		const Uint32 dataSize = vertexCount * sizeof(DebugLineVertex);

		void* mapped = SDL_MapGPUTransferBuffer(device, s_DebugTransferBuffer, true);
		if (!mapped) {
			s_DebugLines.clear();
			return;
		}
		std::memcpy(mapped, s_DebugLines.data(), dataSize);
		SDL_UnmapGPUTransferBuffer(device, s_DebugTransferBuffer);

		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(cmdBuf);
		SDL_GPUTransferBufferLocation src = {};
		src.transfer_buffer = s_DebugTransferBuffer;
		src.offset = 0;

		SDL_GPUBufferRegion dst = {};
		dst.buffer = s_DebugVertexBuffer;
		dst.offset = 0;
		dst.size = dataSize;

		SDL_UploadToGPUBuffer(copyPass, &src, &dst, true);
		SDL_EndGPUCopyPass(copyPass);

		SDL_GPUColorTargetInfo colorTarget = {};
		colorTarget.texture = s_CurrentTarget->GetColorAttachment(0);
		colorTarget.load_op = SDL_GPU_LOADOP_LOAD;
		colorTarget.store_op = SDL_GPU_STOREOP_STORE;

		SDL_GPUDepthStencilTargetInfo depthTarget = {};
		depthTarget.texture = s_CurrentTarget->GetDepthAttachment();
		depthTarget.load_op = SDL_GPU_LOADOP_LOAD;
		depthTarget.store_op = SDL_GPU_STOREOP_STORE;
		depthTarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
		depthTarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

		SDL_GPURenderPass* debugPass = SDL_BeginGPURenderPass(
			cmdBuf,
			&colorTarget,
			1,
			s_CurrentTarget->GetDepthAttachment() ? &depthTarget : nullptr
		);

		SDL_BindGPUGraphicsPipeline(debugPass, s_DebugPipeline);
		glm::mat4 viewProj = MainCamera->GetViewProjectionMatrix();
		SDL_PushGPUVertexUniformData(cmdBuf, 0, &viewProj, sizeof(glm::mat4));

		SDL_GPUBufferBinding binding = {};
		binding.buffer = s_DebugVertexBuffer;
		binding.offset = 0;
		SDL_BindGPUVertexBuffers(debugPass, 0, &binding, 1);

		SDL_DrawGPUPrimitives(debugPass, vertexCount, 1, 0, 0);
		SDL_EndGPURenderPass(debugPass);

		s_DebugLines.clear();
	}
}