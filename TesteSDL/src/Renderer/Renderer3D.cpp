#include "Renderer3D.h"

#include <algorithm>
#include <cmath>
#include <imgui.h>
#include "Core/LeandroMath.h"
#include "Core/Log.h"
#include <Renderer/ShaderCompiler.h>
#include <Core/Application.h>

namespace LE {
	SDL_GPUTexture* Renderer3D::DepthTexture = nullptr;

	std::vector<MeshLight*>* Renderer3D::SceneLights = nullptr;
	glm::vec3 Renderer3D::AmbientLight = { 0.2f, 0.2f, 0.2f };
	LightAlgorithms Renderer3D::LightAlgorithm = Constant;

	Camera* Renderer3D::MainCamera = nullptr;

	SDL_GPUShader* Renderer3D::m_VertexShader = nullptr;
	SDL_GPUShader* Renderer3D::m_FragmentShaderFill = nullptr;
	SDL_GPUShader* Renderer3D::m_FragmentShaderWireframe = nullptr;

	bool Renderer3D::WireframeMode = false;
	bool Renderer3D::UsePerspective = false;
	SDL_GPUGraphicsPipeline* Renderer3D::DefaultPipeline = nullptr;
	SDL_GPUGraphicsPipeline* Renderer3D::WireframePipeline = nullptr;

	GraphicsContext* Renderer3D::s_GraphicsContext = nullptr;
	SDL_GPURenderPass* Renderer3D::s_RenderPass = nullptr;

	const char* vertexShaderSource = R"(
	#version 450

	layout(location = 0) in vec3 inPosition;
	layout(location = 1) in vec3 inNormal;

	layout(location = 0) out vec3 fragWorldPos;
	layout(location = 1) out vec3 fragNormal;
	layout(location = 2) out vec3 fragGouraudColor;

	struct GPULight {
		vec4 posAndType;
		vec4 colorAndMaxDist;
	};

	layout(set = 1, binding = 0) uniform VertexUniforms {
		mat4 modelMatrix;
		mat4 viewProjMatrix;
		mat4 normalMatrix;
		mat4 cameraMatrix;
	} ubo;

	layout(set = 1, binding = 1) uniform LightingUniforms {
		vec4 baseColor;
		vec4 materialProps;
		vec4 ambientLight;
		int lightAlgorithm;
		int numLights;
		int perspective, pad1;
		GPULight lights[16];
	} lightUbo;

	vec3 EvaluateLighting(vec3 normal, vec3 worldPos) {
		vec3 N = normalize(normal);
		vec3 baseCol = lightUbo.baseColor.rgb;
		vec3 ambient = lightUbo.ambientLight.rgb * lightUbo.materialProps.x * baseCol;
		vec3 diffuse = vec3(0.0);
		vec3 specular = vec3(0.0);
		vec3 V = vec3(0.0, 0.0, -1.0);

		for (int i = 0; i < lightUbo.numLights; i++) {
			vec3 lightPos = lightUbo.lights[i].posAndType.xyz;
			float isPoint = lightUbo.lights[i].posAndType.w;
			vec3 lightIntensity = lightUbo.lights[i].colorAndMaxDist.rgb;
			float maxDist = lightUbo.lights[i].colorAndMaxDist.w;

			float dist = distance(worldPos, lightPos);
			float attenuation = 1.0;

			if (isPoint > 0.5) {
				if (dist > maxDist) continue;
				attenuation = pow(1.0 - (clamp(dist / maxDist, 0.0, 1.0)), 2.0);
			}

			vec3 L = normalize(lightPos - worldPos);
			float diff = max(dot(N, L), 0.0);
			diffuse += diff * lightIntensity * lightUbo.materialProps.y * baseCol * attenuation;

			if (diff > 0.0) {
				vec3 R = reflect(-L, N);
				float spec = pow(max(dot(R, V), 0.0), lightUbo.materialProps.w);
				specular += spec * lightIntensity * lightUbo.materialProps.z * attenuation;
			}
		}
		return clamp(ambient + diffuse + specular, 0.0, 1.0);
	}

	void main() {
		vec4 worldPos = ubo.modelMatrix * vec4(inPosition, 1.0);
		vec4 telaPos = worldPos;

		fragWorldPos = worldPos.xyz;
		fragNormal = normalize(mat3(ubo.normalMatrix) * inNormal);

		// Se for Gouraud (1), já calcula a cor no vértice para a GPU interpolar
		if (lightUbo.lightAlgorithm == 1) {
			fragGouraudColor = EvaluateLighting(fragNormal, fragWorldPos);
		} else {
			fragGouraudColor = vec3(0.0);
		}

		gl_Position = ubo.viewProjMatrix * telaPos;
	}
	)";

	const char* fragmentShaderSource = R"(
	#version 450

	layout(location = 0) in vec3 fragWorldPos;
	layout(location = 1) in vec3 fragNormal;
	layout(location = 2) in vec3 fragGouraudColor;

	layout(location = 0) out vec4 outColor;

	struct GPULight {
		vec4 posAndType;
		vec4 colorAndMaxDist;
	};

	layout(set = 3, binding = 0) uniform LightingUniforms {
		vec4 baseColor;
		vec4 materialProps;
		vec4 ambientLight;
		int lightAlgorithm;
		int numLights;
		int perspective, pad1;
		GPULight lights[16];
	} lightUbo;

	vec3 EvaluateLighting(vec3 normal, vec3 worldPos) {
		vec3 N = normalize(normal);
		vec3 baseCol = lightUbo.baseColor.rgb;
		vec3 ambient = lightUbo.ambientLight.rgb * lightUbo.materialProps.x * baseCol;
		vec3 diffuse = vec3(0.0);
		vec3 specular = vec3(0.0);
		vec3 V = vec3(0.0, 0.0, -1.0);

		for (int i = 0; i < lightUbo.numLights; i++) {
			vec3 lightPos = lightUbo.lights[i].posAndType.xyz;
			float isPoint = lightUbo.lights[i].posAndType.w;
			vec3 lightIntensity = lightUbo.lights[i].colorAndMaxDist.rgb;
			float maxDist = lightUbo.lights[i].colorAndMaxDist.w;

			float dist = distance(worldPos, lightPos);
			float attenuation = 1.0;

			if (isPoint > 0.5) {
				if (dist > maxDist) continue;
				attenuation = pow(1.0 - (clamp(dist / maxDist, 0.0, 1.0)), 2.0);
				//fatAtenuacao = glm::pow(1.0f - glm::clamp(lightDistance / light->GetMaxDistance(), 0.0f, 1.0f), 2.0f);
			}

			vec3 L = normalize(lightPos - worldPos);
			float diff = max(dot(N, L), 0.0);
			diffuse += diff * lightIntensity * lightUbo.materialProps.y * baseCol * attenuation;

			if (diff > 0.0) {
				vec3 R = reflect(-L, N);
				float spec = pow(max(dot(R, V), 0.0), lightUbo.materialProps.w);
				specular += spec * lightIntensity * lightUbo.materialProps.z * attenuation;
			}
		}
		return clamp(ambient + diffuse + specular, 0.0, 1.0);
	}

	void main() {
		if (lightUbo.lightAlgorithm == 1) {
			// Gouraud: usa direto a cor interpolada vinda do Vertex Shader
			outColor = vec4(fragGouraudColor, 1.0);
		} 
		else if (lightUbo.lightAlgorithm == 0) {
			// Constant: reconstrói a normal chapada da face usando derivadas de tela
			vec3 flatNormal = normalize(cross(dFdx(fragWorldPos), dFdy(fragWorldPos)));
			if (dot(flatNormal, fragNormal) < 0.0) flatNormal = -flatNormal;
			outColor = vec4(EvaluateLighting(flatNormal, fragWorldPos), 1.0);
		} 
		else {
			// Phong (2): usa a normal interpolada por pixel
			outColor = vec4(EvaluateLighting(fragNormal, fragWorldPos), 1.0);
		}
	}
	)";


	const char* fragmentShaderWireframeSource = R"(
	#version 450

	layout(location = 0) in vec3 fragWorldPos;
	layout(location = 1) in vec3 fragNormal;
	layout(location = 2) in vec3 fragGouraudColor;

	layout(location = 0) out vec4 outColor;

	struct GPULight {
		vec4 posAndType;
		vec4 colorAndMaxDist;
	};

	layout(set = 3, binding = 0) uniform LightingUniforms {
		vec4 baseColor;
		vec4 materialProps;
		vec4 ambientLight;
		int lightAlgorithm;
		int numLights;
		int perspective, pad1;
		GPULight lights[16];
	} lightUbo;

	void main() {
		outColor = vec4(0.0, 0.0, 1.0, 1.0);
	}
	)";

	// Inicializa o renderer de Hardware
	// tudo comentado aqui já
	void Renderer3D::Init()
	{
		SceneLights = nullptr;
		s_GraphicsContext = &LeandroApplication::Get().GetContext();
		MainCamera = nullptr;

		// Cria o zbuffer q a GPU vai usar aqui
		// aparentemente a gpu faz o zbuffer e td mais automaticamente
		// esse zbuffer varia de 0.0 até 1.0 (1.0 é mais longe)
		// usa o znear e zfar como base pra manter no range 0-1
		// (é literalmente só uma textura, mas agnt manda a gpu usar como o zbuffer e td só funciona)
		SDL_GPUTextureCreateInfo depthInfo = {};
		depthInfo.type = SDL_GPU_TEXTURETYPE_2D; // pq a tela é 2D, lógico
		depthInfo.width = s_GraphicsContext->GetWindow()->GetWidth(); // tem q ser do tamanho da tela
		depthInfo.height = s_GraphicsContext->GetWindow()->GetHeight(); // se n, n funciona né fi
		depthInfo.layer_count_or_depth = 1;
		depthInfo.num_levels = 1;
		depthInfo.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT; // aparentemente esse é o tipo de valor padrão q a gpu usa pro zbuffer (float de 32 bits)
		depthInfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET; // aqui agnt fala q é pra usar a textura como zbuffer (depth stencil é tipo pincel de profundidade aka zbuffer)
		DepthTexture = SDL_CreateGPUTexture(s_GraphicsContext->GetDevice(), &depthInfo);
		// vale lembrar q toda vez q a tela muda de tamanho tem q recriar o zbuffer com o novo tamanho e mandar ele pra ser usado pela gpu

		// SHader compilation
		// Da uma olhada nos coméntários da própria função do CompileGLSLToSDLShader (tá no .h)
		m_VertexShader = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), vertexShaderSource, ShaderStage::Vertex, 2);
		m_FragmentShaderFill = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), fragmentShaderSource, ShaderStage::Fragment, 1);
		m_FragmentShaderWireframe = ShaderCompiler::CompileGLSL(s_GraphicsContext->GetDevice(), fragmentShaderWireframeSource, ShaderStage::Fragment, 1);

		CreateGPUPipeline();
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
		SDL_GPUVertexAttribute vertexAttributes[2] = {}; // tamanho 2 pq tem 2 variáveis na struct (dã)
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

		//Aí se quiser adicionar mais atributos é aqui pra baixo né, aí vai colocando vertexAttributes[i+1] (NÃO ESQUECE O LOCATION) (NEM O OFFSET)

		// Target de Cor e Depth Stencil
		SDL_GPUColorTargetDescription colorTargetDesc = {};
		colorTargetDesc.format = SDL_GetGPUSwapchainTextureFormat(s_GraphicsContext->GetDevice(), (SDL_Window*)s_GraphicsContext->GetWindow()->GetBackendWindow());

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
		pipelineInfo.vertex_input_state.num_vertex_attributes = 2; // Lembra de mudar aqui tbm se for adicioanr mais atributos no vertexShader!!!!!!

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
		// TODO: Cria a pipeline do outline

		// Depois de criar o pipeline, o SDL_GPU permite liberar os objetos de shader
		// Decidi não liberar os shaders pra usar posteriormente quando atualiza entre fill e wireframe
		//SDL_ReleaseGPUShader(MainWindow->GPUDevice, vertShader);
		//SDL_ReleaseGPUShader(MainWindow->GPUDevice, fragShader);
	}

	void Renderer3D::Shutdown()
	{
		SDL_ReleaseGPUTexture(s_GraphicsContext->GetDevice(), DepthTexture);
		SDL_ReleaseGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), WireframePipeline);
		SDL_ReleaseGPUGraphicsPipeline(s_GraphicsContext->GetDevice(), DefaultPipeline);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_FragmentShaderFill);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_FragmentShaderWireframe);
		SDL_ReleaseGPUShader(s_GraphicsContext->GetDevice(), m_VertexShader);
	}

	// Faz upload dos vértices da mesh pra GPU
	// PRECISA fazer isso pra funcionar o renderer Hardware
	// Tudo comentado aqui já
	void Renderer3D::UploadMeshToGPU(Mesh& mesh)
	{
		// Não tem mesh, pode ser só um objeto de lógica
		if (mesh.GetObj() == "None" || mesh.GetFaces().empty() || mesh.GetFaces()[0].vertices.size() > 3) { return; }

		std::vector<GPUVertex> gpuVertices;

		auto& localVertices = mesh.GetLocalVertices();
		auto& vertexNormals = mesh.GetVertexNormals();
		auto& faceNormals = mesh.GetNormals();

		if (mesh.GetFaces()[0].vertices.size() > 3) { return; } // Mesh inválida (não triangulada)

		// tem que popular o gpu vertices com o vertice e normal da mehs
		for (const face& f : mesh.GetFaces()) {
			if (f.vertices.size() < 3) continue;

			for (size_t i = 0; i < 3; i++) {
				int vIdx = f.vertices[i];
				glm::vec3 pos = localVertices[vIdx];
				glm::vec3 norm = (vIdx < localVertices.size()) ? vertexNormals[vIdx] : f.normal;
				gpuVertices.push_back({ pos, norm });
			}
		}

		if (gpuVertices.empty()) { return; }
		mesh.GetVertexCount() = static_cast<uint32_t>(gpuVertices.size());
		uint32_t byteSize = mesh.GetVertexCount() * sizeof(GPUVertex);

		// criar vertex buffer (buffer que fica na VRAM da gpu, de onde vai puxar a mesh)
		SDL_GPUBufferCreateInfo bufInfo = {};
		bufInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
		bufInfo.size = byteSize;
		mesh.SetGPUBuffer(SDL_CreateGPUBuffer(s_GraphicsContext->GetDevice(), &bufInfo));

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
		dstReg.buffer = mesh.GetGPUBuffer();
		dstReg.offset = 0;
		dstReg.size = byteSize;

		SDL_UploadToGPUBuffer(copyPass, &srcLoc, &dstReg, false); // aqui sim 'manda' p vram (escreve no commandbuffer na vdd)
		SDL_EndGPUCopyPass(copyPass);
		SDL_SubmitGPUCommandBuffer(commandBuffer); // AQUI SIM ele roda os comando q agnt fez (basicamente só o copypass)

		SDL_ReleaseGPUTransferBuffer(s_GraphicsContext->GetDevice(), transferBuffer); // libera a memória compartilhada pq n vai mais usar
	}

	void Renderer3D::ReleaseMeshGPU(Mesh& mesh)
	{
		SDL_ReleaseGPUBuffer(s_GraphicsContext->GetDevice(), mesh.GetGPUBuffer());
		mesh.SetGPUBuffer(nullptr);
	}

	// é
	void Renderer3D::DrawMeshGPU(Mesh& mesh, SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* renderPass)
	{
		// só em via das dúvidas
		if (!mesh.GetGPUBuffer())
		{
			UploadMeshToGPU(mesh); // Talvez colocar um limite? tentar fazer o upload 3 vezes e marcar a mesh como invalid pra parar de tentar, se n fica spamando erro no cmd
			if (!mesh.GetGPUBuffer())
			{
				LE_CORE_WARN("AVISO: Mesh incompativel com Hardware Renderer!!! Verifique se seu modelo 3D esta triangularizado!!!!");
				return;
			}
		}

		if (Renderer3D::WireframeMode) {
			SDL_BindGPUGraphicsPipeline(renderPass, WireframePipeline);
		}

		// mapeando coordenadas de tela
		VertexUniformData vertUbo = {};
		vertUbo.modelMatrix = mesh.GetTransformMatrix(); // mat4 com as transformações da mesh
		vertUbo.normalMatrix = glm::transpose(glm::inverse(vertUbo.modelMatrix)); // conserta os normais se tiver escalonado não uniformemente

		//// projeção ortográfica ou perspectiva, aplica a transformação da câmera também (gambiarra)
		//glm::mat4 projMatrix;
		//glm::mat4 viewMatrix(1.0f);
		//// matriz da câmera p aplicar
		//glm::mat4 transform = glm::translate(glm::mat4(1.0f), MainWindow->CameraPos);
		//transform = glm::rotate(transform, glm::radians(MainWindow->CameraRot.y), { 0.0f, 1.0f, 0.0f });
		//transform = glm::rotate(transform, glm::radians(MainWindow->CameraRot.x), { 1.0f, 0.0f, 0.0f });

		//if (Renderer3D::UsePerspective) { // aplica perpectiva (usando a criação de matriz de perspectiva)
		//	projMatrix = glm::perspectiveLH_ZO(glm::radians(60.0f), static_cast<float>(MainWindow->Width)/MainWindow->Height, 0.1f, 100000.0f);
		//	projMatrix[1][1] *= -1.0f; // arruma o y (n sei pq tá invertido, talvez arrumar pra usar y = 0 ==> topo da tela)
		//}
		//else { // não aplica perspectiva
		//	projMatrix = glm::ortho(
		//		0.0f, static_cast<float>(MainWindow->Width),
		//		static_cast<float>(MainWindow->Height), 0.0f,
		//		10000.0f, -10000.0f
		//	);
		//}

		//viewMatrix = glm::inverse(transform);
		//vertUbo.cameraMatrix = glm::mat4(1.0f); // nem tá usando isso aqui na vdd, poderia remover

		vertUbo.viewProjMatrix = MainCamera->GetViewProjectionMatrix();

		// dados de material
		MeshMaterial& mat = mesh.GetMaterial();
		FragmentUniformData fragUbo = {};
		fragUbo.baseColor = glm::vec4(mat.baseColor, 1.0f);
		fragUbo.materialProps = glm::vec4(mat.ambientReflection, mat.diffuse, mat.specular, mat.specular_brightness);
		fragUbo.ambientLight = glm::vec4(AmbientLight, 1.0f);
		fragUbo.lightAlgorithm = static_cast<int>(Renderer3D::LightAlgorithm);

		if (SceneLights && mesh.GetAfectedByLights()) {
			int count = std::min(static_cast<int>(SceneLights->size()), MAX_LIGHTS);
			fragUbo.numLights = count;

			for (int i = 0; i < count; i++) {
				MeshLight* light = (*SceneLights)[i];

				float isPoint = (light->GetLightType() != LightType::DirectionalLight) ? 1.0f : 0.0f;
				fragUbo.lights[i].posAndType = glm::vec4(light->GetTransform().Position, isPoint);
				fragUbo.lights[i].colorAndMaxDist = glm::vec4(light->GetLightColor() * light->GetLightIntensity(), light->GetMaxDistance());
			}
		}
		else {
			// caso não for afetado por luz
			fragUbo.numLights = 0;
			fragUbo.ambientLight = glm::vec4(1.0f);
			fragUbo.materialProps = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
			fragUbo.lightAlgorithm = 2;
		}

		// binda os valores em vertex shader e fragment shader
		SDL_PushGPUVertexUniformData(commandBuffer, 0, &vertUbo, sizeof(VertexUniformData));
		SDL_PushGPUVertexUniformData(commandBuffer, 1, &fragUbo, sizeof(FragmentUniformData));
		SDL_PushGPUFragmentUniformData(commandBuffer, 0, &fragUbo, sizeof(FragmentUniformData));

		// faz o Bind do vertex buffer da mesh e desenha
		SDL_GPUBufferBinding binding = {};
		binding.buffer = mesh.GetGPUBuffer(); // aql buffer lá q tem todas os GPUVertex da mesh
		binding.offset = 0;
		// faz o bind né:	    (renderPass,slot, binding , qtd);
		SDL_BindGPUVertexBuffers(renderPass, 0, &binding, 1);
		// aqui manda o comando pra desenhar
		// tem que informar a quantia de vértices, quantas instâncias desenhar, o primeiro vértice (provavelmente nunca vai ser != 0) e a primeira instância
		// Talvez se quiser fazer um objeto q é único mas por algm motivo se repete dezenas de vezes? (partículas???)
		SDL_DrawGPUPrimitives(renderPass, mesh.GetVertexCount(), 1, 0, 0);
		// Desenha cada submesh, porém tem algum problema com a herança do transform nas submeshes
		// e não faço ideia do porque elas tão com problema... (será q é porque ele atualiza a matriz de transformação, mas )
		for (BaseMesh* sm : mesh.GetSubMeshes()) {
			if (sm->GetType() == MeshTypes::Type3D) {
				Mesh& smc = *(static_cast<Mesh*>(sm));
				DrawMeshGPU(smc, commandBuffer, renderPass);
			}
		}

		if (mesh.GetOutline()) {
			// Aqui iria fazer o bind do pipeline de outline e desenhar de novo a mesh
			//SDL_BindGPUGraphicsPipeline(renderPass, WireframePipeline);
			// DrawMeshGPU(mesh, commandBuffer, renderPass);
		}
	}

	void Renderer3D::BeginScene(Camera* camera, const glm::vec3& clearColor)
	{
		MainCamera = camera;
		// limpa a tela com bgColor
		SDL_GPUColorTargetInfo colorTarget = {};
		colorTarget.texture = s_GraphicsContext->GetSwapchainTexture();
		colorTarget.clear_color = { clearColor.x, clearColor.y, clearColor.z, 1.0f };
		colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
		colorTarget.store_op = SDL_GPU_STOREOP_STORE;

		// limpa o zbuffer
		SDL_GPUDepthStencilTargetInfo depthTarget = {};
		depthTarget.texture = Renderer3D::DepthTexture;
		depthTarget.clear_depth = 1.0f;
		depthTarget.load_op = SDL_GPU_LOADOP_CLEAR;
		depthTarget.store_op = SDL_GPU_STOREOP_DONT_CARE;

		// abre o renderPass, vincula o pipelline e aí desenha oq quiser (no caso, as meshes)
		s_RenderPass = SDL_BeginGPURenderPass(s_GraphicsContext->GetCommandBuffer(), &colorTarget, 1, &depthTarget);
		SDL_BindGPUGraphicsPipeline(s_RenderPass, Renderer3D::DefaultPipeline);
	}

	void Renderer3D::DrawMesh(Mesh& mesh)
	{
		DrawMeshGPU(mesh, s_GraphicsContext->GetCommandBuffer(), s_RenderPass);
	}

	void Renderer3D::EndScene()
	{
		// SEMPRE Fechar o render pass 3D aqui
		SDL_EndGPURenderPass(s_RenderPass);
	}

	// Atualiza/Redimensiona o vetor de intersecoes (Software)
	// e o ZBuffer da GPU (Hardware)
	// o ZBuffer do software é redimensionado na função de WINDOW_RESIZE
	// do próprio Editor pq as informações do sotware estão lá mesmo
	// (tem q mudar isso depois inclusive...).
	// tudo comentado aqui já
	void Renderer3D::UpdateResize() {
		// Tem que redimensionar as intersecoes também, não fiz um if pra separar entre software e hardware
		// pq pode acontecer da pessoa aumentar a janela em hardware e trocar pra software
		// aí crasha td pq o intersecoes teria q ser reatualizado quando troca de renderere e etc... mt chato, só 
		// deixa atualizar tudo logo de uma vez q n faz mal p ngm... (menos p consumo de ram adlskfhjhksjdfhlakjs)

		// AAAAAAAAAAAA!!!!! AAA!! JESUS
		if (MainCamera) MainCamera->OnResize();

		// OBLITERA O ZBUFFER DA FACE DA TERRA kjahshdkjasdghfjkswdrhfajklshlfgkashjklfhs djklfhasdlk
		SDL_ReleaseGPUTexture(s_GraphicsContext->GetDevice(), DepthTexture);

		// Recria o zbuffer se n fica tudo preto e fudeu o renderer
		// n vou re-comentar tudo q é isso aqui -> olha lá no Renderer3D::Init()
		SDL_GPUTextureCreateInfo depthInfo = {};
		depthInfo.type = SDL_GPU_TEXTURETYPE_2D;
		depthInfo.width = s_GraphicsContext->GetWindow()->GetWidth();
		depthInfo.height = s_GraphicsContext->GetWindow()->GetHeight();
		depthInfo.layer_count_or_depth = 1;
		depthInfo.num_levels = 1;
		depthInfo.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
		depthInfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
		DepthTexture = SDL_CreateGPUTexture(s_GraphicsContext->GetDevice(), &depthInfo);
	}
}