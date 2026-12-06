#include "AssetManager.h"
#include <Core/Log.h>
#include <Core/LeandroMath.h>

#include <filesystem>
#include <fstream>


#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#endif
#include "Renderer/Renderer3D.h"

std::vector<std::shared_ptr<LE::MeshAsset>> LE::AssetManager::m_MeshAssetCache = {};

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
			LE_CORE_TRACE("USING CACHED OBJ");
			return meshAsset;
		}
	}
	// Caso constrário carrega o obj e retorna um novo shared pointer
	std::shared_ptr<MeshAsset> newMesh = std::make_shared<MeshAsset>();
	
	LoadObjFile(path, newMesh); //carrega na gpu/vram
	//salva cache
	m_MeshAssetCache.emplace_back(newMesh);

	return newMesh;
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
	ofn.lpstrFilter = "Wavefront OBJ (*.obj)\0*.obj\0Todos os Arquivos (*.*)\0*.*\0";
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
	if (path.empty()) {
		mesh = nullptr;
		return;
	}
	// CARREGANDO UM ARQUIVO OBJ
	std::ifstream file;

	file.open(path, std::ifstream::in);
	if (!file.is_open()) {
		LE_CORE_ERROR("FALHA AO ABRIR O ARQUIVO OBJ: " + path);
		mesh = nullptr;
		return;
	}

	std::string line;
	std::vector<glm::vec3> localVertex = {};
	std::vector<glm::vec3> normalsVertex = {};
	// os 3 índices dos vértices da face e a normal da face:
	std::vector<glm::ivec3> facesIndexes = {}; 
	std::vector<glm::ivec3> normalsIndexes = {}; 

	LE_CORE_INFO("Loading obj...");
	while (std::getline(file, line))
	{
		std::stringstream sstream(line);

		std::string prefix;
		sstream >> prefix;

		if (prefix.size() > 0)
		{
			if ("mtlib" == prefix)
			{
				// Carregar mtlib
				//LE_CORE_TRACE("LOAD MTLIB");
			}
			else if ("v" == prefix)
			{
				// vértices
				//LE_CORE_TRACE("LOAD VERTICES");
				// pegar os vértices
				glm::vec3 loadedVertex;
				sstream >> loadedVertex.x >> loadedVertex.y >> loadedVertex.z;

				//mesh->addVertex(loadedVertex);
				localVertex.emplace_back(loadedVertex);
			}
			else if ("vn" == prefix)
			{
				// OS VN (VERTEX NORMAL) SÃO AS NORMAIS DOS VÉRTICES, NÃO DAS FACES!!
				// normals
				//LE_CORE_TRACE("LOAD NORMALS");
				glm::vec3 loadedNormal;
				sstream >> loadedNormal.x >> loadedNormal.y >> loadedNormal.z;

				//mesh->addNormal(loadedNormal);
				normalsVertex.emplace_back(loadedNormal);
			}
			else if ("vt" == prefix)
			{
				// texture coordenadas
				//LE_CORE_TRACE("LOAD TEXTURE COORDS");

			}
			else if ("usemtl" == prefix)
			{
				//LE_CORE_TRACE("USE MTL");
				// mtl pelo jeito é tipo uma textura, vai indicar o nome do arquivo mtl na mesma pasta (ou o caminho)
				// aí lá no mtl vai ter o endereço/caminho/nome das texturas pra carregar

			}
			else if ("f" == prefix)
			{
				// @Mattsu TODO: Verificar aqui se a face f tem 3 vértices ou mais, se tiver 3, ok
				// se tiver 4 ou mais, aí marca sla um booleano ou algo assim pra fazer a triangulação da mesh aqui
				// assim que terminar o while, o problema é q provavelmente vai ter q descartar todo o vetor
				// de faces que foi salvo, os normais e etc... mas acontce nas melhores famílias né

				std::string indexGroup;
				std::vector<int> facesVertexIndices = {};
				std::vector<int> normalIndices = {};

				while (sstream >> indexGroup)
				{
					std::vector<std::string> indices = split(indexGroup, '/');
					facesVertexIndices.push_back(std::stoi(indices[0]) - 1);
					normalIndices.push_back(std::stoi(indices[2]) - 1);

					if (1 == indices.size())
					{

					}
					else if (2 == indices.size())
					{

					}
					else if (3 == indices.size())
					{

					}
					else
					{
						// ERROR
					}
				}

				// se tiver mais de 3 vértices
				if (facesVertexIndices.size() > 3) {
					// triangula a face em várias faces de 3 vértices
					for (size_t i = 1; i < facesVertexIndices.size() - 1; ++i) {
						glm::ivec3 triangleIndices = { facesVertexIndices[0], facesVertexIndices[i], facesVertexIndices[i + 1]};
						glm::ivec3 triangleNormals = { normalIndices[0], normalIndices[i], normalIndices[i + 1] };
						facesIndexes.push_back(triangleIndices);
						normalsIndexes.push_back(triangleNormals);
					}
				}
				else if (facesVertexIndices.size() == 3) {
					glm::ivec3 triangleIndices = { facesVertexIndices[0], facesVertexIndices[1], facesVertexIndices[2] };
					glm::ivec3 triangleNormals = { normalIndices[0], normalIndices[1], normalIndices[2] };
					facesIndexes.push_back(triangleIndices);
					normalsIndexes.push_back(triangleNormals);
				}
				else
				{
					continue;
				}
			}
		}
	}

	mesh->FilePath = path;

	// calcular os vertexNormals
	//mesh->GetVertexNormals() = std::vector<glm::vec3>(mesh->GetLocalVertices().size());
	//for (face& f : mesh->GetFaces()) {
	//	glm::vec3 vertexA = mesh->GetLocalVertices()[f.vertices[0]];
	//	glm::vec3 vertexB = mesh->GetLocalVertices()[f.vertices[1]];
	//	glm::vec3 vertexC = mesh->GetLocalVertices()[f.vertices[2]];

	//	glm::vec3 faceNormal = glm::normalize(glm::cross((vertexC - vertexA), (vertexB - vertexA)));
	//	faceNormal = f.normal;
	//	for (int i : f.vertices) {
	//		mesh->GetVertexNormals()[i] += faceNormal;
	//	}
	//}
	//// normalizar os normais das vértices
	//for (glm::vec3& vn : mesh->GetVertexNormals()) {
	//	if (glm::length(vn) <= 0) { continue; }
	//	vn = glm::normalize(vn);
	//}

	// Calcular o minmax da BoundingBox dessa mesh
	glm::vec3 minV(FLT_MAX);
	glm::vec3 maxV(-FLT_MAX);
	for (const glm::vec3& v : localVertex) {
		minV = glm::min(minV, v);
		maxV = glm::max(maxV, v);
	}
	mesh->LocalMin = minV;
	mesh->LocalMax = maxV;

	// Para poder utilizar a mesh no renderer de hardware
	//LE::Renderer3D::UploadMeshToGPU(*mesh);

	std::vector<GPUVertex> gpuVertices;
	gpuVertices.reserve(facesIndexes.size() * 3);

	for (size_t i = 0; i < facesIndexes.size(); i++) {
		const glm::ivec3& f = facesIndexes[i];
		const glm::ivec3& n = normalsIndexes[i];

		for (int j = 0; j < 3; j++) {
			int vIdx = f[j];
			int nIdx = n[j];

			glm::vec3 pos = localVertex[vIdx];
			glm::vec3 norm = normalsVertex[nIdx];

			gpuVertices.push_back({ pos, norm });
		}
	}

	// aqui daí a mesh sai com o GPUBuffer e o vertex count setados e prontos!
	LE::Renderer3D::UploadMeshToGPU(mesh, gpuVertices);

	file.close();
}

std::vector<std::string> LE::AssetManager::split(const std::string& str, char delim)
{
	std::vector<std::string> items;
	std::stringstream sstream(str);
	std::string item;

	while (std::getline(sstream, item, delim))
		items.push_back(item);

	return items;
}
