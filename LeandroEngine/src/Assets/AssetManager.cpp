#include "AssetManager.h"
#include <Core/Log.h>
#include <Core/LeandroMath.h>
#include <Renderer/Renderer3D.h>

#include <filesystem>
#include <fstream>
#include <charconv>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#endif
#pragma comment(lib, "Shlwapi.lib")
#include <shlwapi.h>


#define TINYGLTF_IMPLEMENTATION
#define TINYGLYF_NO_STB_IMAGE_WRITE
#define STB_IMAGE_IMPLEMENTATION
#include <tiny_gltf_v3.h>
#include <stb_image.h>

std::vector<std::shared_ptr<LE::MeshAsset>> LE::AssetManager::m_MeshAssetCache = {};
std::vector<std::shared_ptr<LE::TextureAsset>> LE::AssetManager::m_TextureAssetCache = {};

void LE::AssetManager::Init()
{
	//se precisar
	LE_CORE_INFO("Asset Manager Initialized!");
}

void LE::AssetManager::Shutdown(){
	for (std::shared_ptr<MeshAsset> m: m_MeshAssetCache) {
		LE::Renderer3D::ReleaseMeshGPU(m);
	}
	m_MeshAssetCache.clear();
	for (std::shared_ptr<TextureAsset> t : m_TextureAssetCache) {
		//LE::Renderer3D::ReleaseTextureGPU(t); // TODO
	}
	m_TextureAssetCache.clear();
}

std::shared_ptr<LE::MeshAsset> LE::AssetManager::LoadMesh(std::string path)
{
	path = LE::AssetManager::ToRelativeAssetPath(path);
	if (path.empty()) {
		return nullptr;
	}

	// primeiro verificar em cache se já tem a mesh carregada
	for (std::shared_ptr<MeshAsset> meshAsset : m_MeshAssetCache) {
		if (meshAsset->FilePath == path) {
			LE_CORE_TRACE("USING CACHED MODEL: " + path);
			return meshAsset;
		}
	}
	// Caso constrário carrega o obj e retorna um novo shared pointer
	std::shared_ptr<MeshAsset> newMesh = std::make_shared<MeshAsset>();
	
	if (std::filesystem::absolute(path).extension() == ".gltf" || std::filesystem::absolute(path).extension() == ".glb") {
		LoadGLTFFile(path, newMesh);
	}
	else {
		LoadObjFile(path, newMesh); //carrega na gpu/vram
	}

	//salva cache
	m_MeshAssetCache.emplace_back(newMesh);

	return newMesh;
}

std::shared_ptr<LE::TextureAsset> LE::AssetManager::LoadTexture(std::string path)
{
	path = LE::AssetManager::ToRelativeAssetPath(path);
	if (path.empty()) {
		return nullptr;
	}

	for (std::shared_ptr<TextureAsset> textureAsset : m_TextureAssetCache) {
		if (textureAsset->FilePath == path) {
			LE_CORE_TRACE("USING CACHED TEXTURE: " + path);
			return textureAsset;
		}
	}

	std::shared_ptr<TextureAsset> newTexture = std::make_shared<TextureAsset>();
	int w, h, channels;
	unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &channels, 4);

	if (pixels) {
		LE::Renderer3D::UploadTextureToGPU(newTexture, pixels, w, h);
		stbi_image_free(pixels);
		newTexture->FilePath = path;
	}
	else {
		return nullptr;
	}
	m_TextureAssetCache.emplace_back(newTexture);

	return newTexture;
}

std::string LE::AssetManager::OpenObjFileDialog() // https://winprog.org/tutorial/app_two.html
{
#ifdef _WIN32
	char filePath[MAX_PATH] = {};

	OPENFILENAMEA ofn;
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = nullptr;
	ofn.lpstrFile = filePath;
	ofn.nMaxFile = sizeof(filePath);
	// Filtro: Nome exibido \0 Extensão \0
	ofn.lpstrFilter = "GLTF (*.gltf); GLB (*.glb)\0*.gltf;*.glb\0Todos os Arquivos (*.*)\0*.*\0";
	ofn.nFilterIndex = 1;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

	if (GetOpenFileNameA(&ofn) == TRUE)
	{
		return ToRelativeAssetPath(ofn.lpstrFile);
	}
#endif
	return ""; // se cancelar
}

std::string LE::AssetManager::OpenLuaFileDialog() // https://winprog.org/tutorial/app_two.html
{
#ifdef _WIN32
	char filePath[MAX_PATH] = {};

	OPENFILENAMEA ofn;
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = nullptr;
	ofn.lpstrFile = filePath;
	ofn.nMaxFile = sizeof(filePath);
	// Filtro: Nome exibido \0 Extensão \0
	ofn.lpstrFilter = "Lua Script (*.lua)\0*.lua\0Todos os Arquivos (*.*)\0*.*\0";
	ofn.nFilterIndex = 1;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

	if (GetOpenFileNameA(&ofn) == TRUE)
	{
		return ToRelativeAssetPath(ofn.lpstrFile);
	}
#endif
	return ""; // se cancelar
}

std::string LE::AssetManager::OpenImageFileDialog()
{
#ifdef _WIN32
	char filePath[MAX_PATH] = {};

	OPENFILENAMEA ofn;
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = nullptr;
	ofn.lpstrFile = filePath;
	ofn.nMaxFile = sizeof(filePath);
	// Filtro: Nome exibido \0 Extensão \0
	ofn.lpstrFilter = "Image PNG (*.png)\0*.png\0Todos os Arquivos (*.*)\0*.*\0";
	ofn.nFilterIndex = 1;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

	if (GetOpenFileNameA(&ofn) == TRUE)
	{
		return ToRelativeAssetPath(ofn.lpstrFile);
	}
#endif
	return ""; // se cancelar
}

std::string LE::AssetManager::OpenSaveProjectDialog() { //https://winprog.org/tutorial/app_two.html
#ifdef _WIN32

	OPENFILENAMEA ofn;
	CHAR szFile[MAX_PATH] = { 0 };

	ZeroMemory(&ofn, sizeof(OPENFILENAMEA));
	ofn.lStructSize = sizeof(OPENFILENAMEA);
	ofn.hwndOwner = nullptr;
	ofn.lpstrFile = szFile;
	ofn.nMaxFile = sizeof(szFile);

	ofn.lpstrFilter = "Project Files (*.leproj)\0*.leproj\0All files (*.*)\0*.*\0";
	ofn.nFilterIndex = 1;
	ofn.lpstrDefExt = "leproj";

	ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
	if (GetSaveFileNameA(&ofn) == TRUE) {
		return std::string(ofn.lpstrFile);
	}

#endif
	return ""; // se cancelar
}

std::string LE::AssetManager::OpenLoadProjectDialog() {
#ifdef _WIN32
	char filePath[MAX_PATH] = {};

	OPENFILENAMEA ofn;
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = nullptr;
	ofn.lpstrFile = filePath;
	ofn.nMaxFile = sizeof(filePath);
	// Filtro: Nome exibido \0 Extensão \0
	ofn.lpstrFilter = "Project Files (*.leproj)\0*.leproj\0All files (*.*)\0*.*\0";
	ofn.nFilterIndex = 1;
	ofn.lpstrDefExt = "leproj";
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

	if (GetOpenFileNameA(&ofn) == TRUE)
	{
		return std::string(ofn.lpstrFile);
	}
#endif
	return ""; // se cancelar
}

std::string LE::AssetManager::ToRelativeAssetPath(const std::string& rawPath)
{
	if (rawPath.empty() || rawPath == "None") return "";

	std::error_code ec;
	std::filesystem::path cwd = std::filesystem::current_path(ec);
	std::filesystem::path assetsDir = std::filesystem::weakly_canonical(cwd / "Assets", ec);
	std::filesystem::path targetPath = std::filesystem::weakly_canonical(rawPath, ec);

	if (!ec) {
		std::filesystem::path rel = std::filesystem::relative(targetPath, assetsDir, ec);
		if (!ec && !rel.empty() && rel != "." && *rel.begin() != "..") {
			return "./Assets/" + rel.generic_string();
		}
	}

	std::string normalized = rawPath;
	std::replace(normalized.begin(), normalized.end(), '\\', '/');

	std::string lower = normalized;
	for (char& c : lower) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	}

	size_t pos = lower.rfind("/assets/");
	std::string subPath;
	if (pos != std::string::npos) {
		subPath = normalized.substr(pos + 8);
	}
	else if (lower.rfind("assets/", 0) == 0) {
		subPath = normalized.substr(7);
	}

	if (!subPath.empty() && subPath.find("..") == std::string::npos) {
		std::string candidate = "./Assets/" + subPath;
		if (std::filesystem::exists(candidate, ec)) {
			return candidate;
		}
	}

	LE_CORE_ERROR("Arquivo recusado (precisa estar dentro de ./Assets): " + rawPath + " | CWD atual: " + cwd.string());
	return "";
}

void LE::AssetManager::LoadObjFile(std::string path, std::shared_ptr<LE::MeshAsset> mesh)
{
	// O path já deveria vir com o caminho relativo!!!
	if (path.empty() || !mesh) {
		return;
	}

	// CARREGANDO UM ARQUIVO OBJ (leitura única para a RAM em modo binário)
	std::ifstream file(path, std::ios::binary | std::ios::ate);
	if (!file.is_open()) {
		LE_CORE_ERROR("FALHA AO ABRIR O ARQUIVO OBJ: " + path);
		return;
	}

	std::streamsize fileSize = file.tellg();
	if (fileSize <= 0) {
		LE_CORE_ERROR("ARQUIVO OBJ VAZIO: " + path);
		return;
	}

	std::string buffer(static_cast<size_t>(fileSize), '\0');
	file.seekg(0, std::ios::beg);
	file.read(buffer.data(), fileSize);

	size_t estimatedVerts = static_cast<size_t>(fileSize) / 100 + 16;

	std::vector<glm::vec3> localVertex;
	std::vector<glm::ivec3> triangles;
	localVertex.reserve(estimatedVerts);
	triangles.reserve(estimatedVerts * 2);

	// Reutilizado a cada face para evitar alocações na heap dentro do loop
	std::vector<int> facesVertexIndices;
	facesVertexIndices.reserve(8);

	// Calcular o minmax da BoundingBox dessa mesh durante a própria leitura
	glm::vec3 minV(FLT_MAX);
	glm::vec3 maxV(-FLT_MAX);

	auto parseFloat = [](const char*& p, const char* end, float& out) -> bool {
		while (p < end && (*p == ' ' || *p == '\t')) ++p;
		if (p < end && *p == '+') ++p;
		auto res = std::from_chars(p, end, out);
		if (res.ec != std::errc()) return false;
		p = res.ptr;
		return true;
		};

	auto parseInt = [](const char*& p, const char* end, int& out) -> bool {
		while (p < end && (*p == ' ' || *p == '\t')) ++p;
		if (p < end && *p == '+') ++p;
		auto res = std::from_chars(p, end, out);
		if (res.ec != std::errc()) return false;
		p = res.ptr;
		return true;
		};

	auto pushTriangle = [&](int i0, int i1, int i2) {
		int v0 = facesVertexIndices[i0];
		int v1 = facesVertexIndices[i1];
		int v2 = facesVertexIndices[i2];
		int vertCount = static_cast<int>(localVertex.size());

		if (v0 < 0 || v0 >= vertCount ||
			v1 < 0 || v1 >= vertCount ||
			v2 < 0 || v2 >= vertCount) {
			return;
		}
		triangles.emplace_back(v0, v1, v2);
		};

	LE_CORE_INFO("Loading obj...");

	const char* ptr = buffer.data();
	const char* end = ptr + buffer.size();

	while (ptr < end)
	{
		const char* nl = static_cast<const char*>(std::memchr(ptr, '\n', static_cast<size_t>(end - ptr)));
		const char* lineEnd = nl ? nl : end;
		const char* p = ptr;
		ptr = nl ? (nl + 1) : end;

		if (lineEnd > p && *(lineEnd - 1) == '\r') --lineEnd;
		while (p < lineEnd && (*p == ' ' || *p == '\t')) ++p;

		size_t len = static_cast<size_t>(lineEnd - p);
		if (len == 0 || p[0] == '#') continue;

		if (len >= 2 && p[0] == 'v' && (p[1] == ' ' || p[1] == '\t'))
		{
			// vértices
			p += 2;
			glm::vec3 loadedVertex(0.0f);
			if (parseFloat(p, lineEnd, loadedVertex.x) &&
				parseFloat(p, lineEnd, loadedVertex.y) &&
				parseFloat(p, lineEnd, loadedVertex.z))
			{
				localVertex.emplace_back(loadedVertex);
				minV = glm::min(minV, loadedVertex);
				maxV = glm::max(maxV, loadedVertex);
			}
		}
		else if (len >= 2 && p[0] == 'f' && (p[1] == ' ' || p[1] == '\t'))
		{
			// Lê todos os vértices da face e garante a triangulação
			p += 2;
			facesVertexIndices.clear();

			while (p < lineEnd)
			{
				while (p < lineEnd && (*p == ' ' || *p == '\t')) ++p;
				if (p >= lineEnd) break;

				const char* tokEnd = p;
				while (tokEnd < lineEnd && *tokEnd != ' ' && *tokEnd != '\t') ++tokEnd;

				const char* tp = p;
				int rawV = 0;
				if (parseInt(tp, tokEnd, rawV))
				{
					int vIdx = (rawV < 0) ? (static_cast<int>(localVertex.size()) + rawV) : (rawV - 1);
					facesVertexIndices.push_back(vIdx);
				}

				p = tokEnd;
			}

			// se tiver mais de 3 vértices, triangula a face em várias faces de 3 vértices
			if (facesVertexIndices.size() > 3)
			{
				for (size_t i = 1; i + 1 < facesVertexIndices.size(); ++i)
				{
					pushTriangle(0, static_cast<int>(i), static_cast<int>(i + 1));
				}
			}
			else if (facesVertexIndices.size() == 3)
			{
				pushTriangle(0, 1, 2);
			}
		}
	}

	mesh->FilePath = path;

	// Recalcular todas as vertex normals a partir das faces trianguladas
	std::vector<glm::vec3> vertexNormals(localVertex.size(), glm::vec3(0.0f));
	for (const glm::ivec3& tri : triangles)
	{
		const glm::vec3& vertexA = localVertex[tri.x];
		const glm::vec3& vertexB = localVertex[tri.y];
		const glm::vec3& vertexC = localVertex[tri.z];

		// Produto vetorial sem normalizar antes da soma pondera pela área do triângulo e evita NaN em faces degeneradas
		glm::vec3 faceNormal = glm::cross(vertexB - vertexA, vertexC - vertexA);
		vertexNormals[tri.x] += faceNormal;
		vertexNormals[tri.y] += faceNormal;
		vertexNormals[tri.z] += faceNormal;
	}

	// Normalizar as normais dos vértices
	for (glm::vec3& vn : vertexNormals)
	{
		if (glm::dot(vn, vn) > 1e-12f) {
			vn = glm::normalize(vn);
		}
		else {
			vn = glm::vec3(0.0f, 1.0f, 0.0f);
		}
	}

	if (localVertex.empty()) {
		minV = glm::vec3(0.0f);
		maxV = glm::vec3(0.0f);
	}
	mesh->LocalMin = minV;
	mesh->LocalMax = maxV;

	// Montar o buffer final para a GPU usando as normais recalculadas
	std::vector<GPUVertex> gpuVertices;
	gpuVertices.reserve(triangles.size() * 3);

	for (const glm::ivec3& tri : triangles)
	{
		gpuVertices.push_back({ localVertex[tri.x], vertexNormals[tri.x], { 0.0f, 0.0f } });
		gpuVertices.push_back({ localVertex[tri.y], vertexNormals[tri.y], { 0.0f, 0.0f } });
		gpuVertices.push_back({ localVertex[tri.z], vertexNormals[tri.z], { 0.0f, 0.0f } });
	}

	mesh->SubMeshes.clear();
	mesh->SubMeshes.push_back({ 0, (uint32_t)gpuVertices.size(), LE::Renderer3D::s_WhiteTexture });

	// aqui daí a mesh sai com o GPUBuffer e o vertex count setados e prontos!
	LE::Renderer3D::UploadMeshToGPU(mesh, gpuVertices);
}

struct accessorData {
	accessorData(int32_t idx, tg3_model& model) {
		if (idx >= 0) {
			accessor = model.accessors[idx];
			if (accessor.buffer_view >= 0) {
				bufView = model.buffer_views[accessor.buffer_view];
				buf = model.buffers[bufView.buffer];
				basePtr = buf.data.data + bufView.byte_offset + accessor.byte_offset;
				stride = tg3_accessor_byte_stride(&accessor, &bufView);
			}
		}
	}

	tg3_accessor accessor = {};
	tg3_buffer_view bufView = {};
	tg3_buffer buf = {};
	const uint8_t* basePtr = nullptr;
	int32_t stride = 0;
};

void LE::AssetManager::LoadGLTFFile(std::string path, std::shared_ptr<LE::MeshAsset> mesh)
{
	tg3_parse_options opts;
	tg3_error_stack errors;
	tg3_model model;

	tg3_parse_options_init(&opts);
	tg3_error_stack_init(&errors);

	tg3_error_code err = tg3_parse_file(&model, &errors, path.c_str(), path.size(), &opts);
	if (err != TG3_OK) {
		for (uint32_t i = 0; i < errors.count; i++) {
			std::string errorMessage = "[" + std::to_string((int)errors.entries[i].severity) + "]" + (errors.entries[i].message ? (std::string(errors.entries[i].message)) : "(null)");
			LE_ERROR(errorMessage);
			//fprintf(stderr, "[%d] %s\n", (int)errors.entries[i].severity, errors.entries[i].message ? errors.entries[i].message : "(null)");
		}
		tg3_model_free(&model);
		tg3_error_stack_free(&errors);
		return;
	}

	// use mode here
	std::vector<GPUVertex> gpuVertices;
	glm::vec3 minV(FLT_MAX);
	glm::vec3 maxV(-FLT_MAX);

	std::vector<std::shared_ptr<TextureAsset>> loadedImages(model.images_count, nullptr);
	mesh->SubMeshes.clear();

	for (uint32_t i = 0; i < model.meshes_count; i++) {
		tg3_mesh meshData = model.meshes[i];
		for (uint32_t j = 0; j < meshData.primitives_count; j++) {
			tg3_primitive prim = meshData.primitives[j];
			if (prim.mode != TG3_MODE_TRIANGLES) { continue; }

			int32_t posAccessorIdx = -1;
			int32_t normAccessorIdx = -1;
			int32_t uvAccessorIdx = -1;

			for (uint32_t k = 0; k < prim.attributes_count; k++) {
				tg3_str_int_pair attr = prim.attributes[k];
				tg3_str key = attr.key;
				std::string_view currentAttr = std::string_view(key.data, key.len);
				if (currentAttr == "POSITION") {
					posAccessorIdx = attr.value;
				}
				else if (currentAttr == "NORMAL") {
					normAccessorIdx = attr.value;
				}
				else if (currentAttr == "TEXCOORD_0") {
					uvAccessorIdx = attr.value;
				}
			}

			if (posAccessorIdx < 0) { continue; }
			accessorData posAccessor(posAccessorIdx, model);
			accessorData normAccessor(normAccessorIdx, model);
			accessorData uvAccessor(uvAccessorIdx, model);
			
			auto addVertex = [&](uint32_t vIdx) {
				glm::vec3 pos(0.0f);
				std::memcpy(&pos, posAccessor.basePtr + (size_t)vIdx * posAccessor.stride, sizeof(glm::vec3));
				
				glm::vec3 norm(0.0f, 1.0f, 0.0f);
				if (normAccessor.basePtr) {
					std::memcpy(&norm, normAccessor.basePtr + (size_t)vIdx * normAccessor.stride, sizeof(glm::vec3));
				}

				// TODO usar UV para texturas aqui!!!!
				glm::vec2 uv(0.0f);
				if (uvAccessor.basePtr) {
					std::memcpy(&uv, uvAccessor.basePtr + (size_t)vIdx * uvAccessor.stride, sizeof(glm::vec2));
				}

				minV = glm::min(minV, pos);
				maxV = glm::max(maxV, pos);
				gpuVertices.push_back({ pos, norm, uv });
			};

			uint32_t firstVertex = static_cast<uint32_t>(gpuVertices.size());

			if (prim.indices >= 0) {
				accessorData idxAccessor(prim.indices, model);
				if (!idxAccessor.basePtr) { continue; }

				for (uint64_t idx = 0; idx < idxAccessor.accessor.count; idx++) {
					const uint8_t* ptr = idxAccessor.basePtr + (size_t)idx * idxAccessor.stride;
					uint32_t vIdx = 0;

					if (idxAccessor.accessor.component_type == TG3_COMPONENT_TYPE_UNSIGNED_SHORT) {
						uint16_t val = 0;
						std::memcpy(&val, ptr, sizeof(uint16_t));
						vIdx = val;
					}
					else if (idxAccessor.accessor.component_type == TG3_COMPONENT_TYPE_UNSIGNED_INT) {
						std::memcpy(&vIdx, ptr, sizeof(uint32_t));
					}
					else if (idxAccessor.accessor.component_type == TG3_COMPONENT_TYPE_UNSIGNED_BYTE) {
						vIdx = *ptr;
					}

					addVertex(vIdx);
				}
			}
			else {
				for (uint64_t vIdx = 0; vIdx < posAccessor.accessor.count; vIdx++) {
					addVertex(static_cast<uint32_t>(vIdx));
				}
			}

			uint32_t vertexCount = static_cast<uint32_t>(gpuVertices.size()) - firstVertex;
			if (vertexCount == 0) { continue; }

			std::shared_ptr<TextureAsset> primTexture = nullptr;
			if (prim.material >= 0) {
				int32_t texIdx = model.materials[prim.material].pbr_metallic_roughness.base_color_texture.index;
				if (texIdx >= 0) {
					int32_t imgIdx = model.textures[texIdx].source;
					if (imgIdx >= 0) {
						if (!loadedImages[imgIdx]) {
							tg3_image img = model.images[imgIdx];
							if (img.buffer_view >= 0) {
								std::string textureName = std::string(meshData.name.data, meshData.name.len) + "";
								
								for (std::shared_ptr<TextureAsset> textureAsset : m_TextureAssetCache) {
									if (textureAsset->FilePath == textureName) {
										LE_CORE_TRACE("USING CACHED TEXTURE: " + path);
										loadedImages[imgIdx] = textureAsset;
									}
								}

								if (!loadedImages[imgIdx]) {
									tg3_buffer_view bufView = model.buffer_views[img.buffer_view];
									const uint8_t* rawBytes = model.buffers[bufView.buffer].data.data + bufView.byte_offset;
									int w, h, channels;
									unsigned char* pixels = stbi_load_from_memory(rawBytes, (int)bufView.byte_length, &w, &h, &channels, 4);
									if (pixels) {
										std::shared_ptr<TextureAsset> newTexture = std::make_shared<TextureAsset>();
										LE::Renderer3D::UploadTextureToGPU(newTexture, pixels, w, h);
										stbi_image_free(pixels);

										newTexture->FilePath = textureName;
										loadedImages[imgIdx] = newTexture;
										m_TextureAssetCache.emplace_back(newTexture);
									}
								}
							}
							else if (img.uri.len > 0) {
								std::string uri = std::string(img.uri.data, img.uri.len);
								UrlUnescapeA(uri.data(), nullptr, nullptr, URL_UNESCAPE_INPLACE | URL_UNESCAPE_AS_UTF8);
								uri.resize(std::strlen(uri.c_str()));
								std::filesystem::path imgPath = std::filesystem::path(path).parent_path() / uri;
								
								std::shared_ptr<TextureAsset> newTexture = LoadTexture(imgPath.string());
								loadedImages[imgIdx] = newTexture;
							}
						}
						primTexture = loadedImages[imgIdx];
					}
				}
			}
			std::string submeshName = model.materials_count > 0 ? std::string(model.materials[prim.material].name.data, model.materials[prim.material].name.len) : "Null";
			mesh->SubMeshes.push_back({ firstVertex, vertexCount, primTexture, submeshName });
		}
	}

	mesh->FilePath = path;
	if (gpuVertices.empty()) {
		minV = glm::vec3(0.0f);
		maxV = glm::vec3(0.0f);
	}
	mesh->LocalMin = minV;
	mesh->LocalMax = maxV;

	// Cria a Texture Asset

	//mesh->Texture = std::make_shared<TextureAsset>();

	//if (model.images_count > 0) {
	//	tg3_image img = model.images[0];
	//	tg3_buffer_view bufView = model.buffer_views[img.buffer_view];
	//	const uint8_t* rawBytes = model.buffers[bufView.buffer].data.data + bufView.byte_offset;
	//	int w;
	//	int h;
	//	int channels;
	//	unsigned char* pixels = stbi_load_from_memory(rawBytes, (int)bufView.byte_length, &w, &h, &channels, 4);
	//	LE::Renderer3D::UploadTextureToGPU(mesh->Texture, pixels, w, h);
	//	stbi_image_free(pixels);
	//}

	LE::Renderer3D::UploadMeshToGPU(mesh, gpuVertices);

	tg3_model_free(&model);
	tg3_error_stack_free(&errors);
}
