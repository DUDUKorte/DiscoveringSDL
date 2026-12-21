#pragma once
#include <string>
#include <memory>
#include "MeshAsset.h"
#include "TextureAsset.h"

class Mesh;

namespace LE {
	class AssetManager {
	public:
		static void Init();
		static void Shutdown();

		static std::shared_ptr<MeshAsset> LoadMesh(std::string path);
		static std::shared_ptr<TextureAsset> LoadTexture(std::string path);

		static std::string OpenObjFileDialog();
		static std::string OpenLuaFileDialog();
		static std::string OpenImageFileDialog();
		static std::string OpenSaveProjectDialog();
		static std::string OpenLoadProjectDialog();
		static std::string ToRelativeAssetPath(const std::string& rawPath);

	private:
		static void LoadObjFile(std::string path, std::shared_ptr<LE::MeshAsset> mesh);
		static void LoadGLTFFile(std::string path, std::shared_ptr<LE::MeshAsset> mesh);
	
	private:
		static std::vector<std::shared_ptr<MeshAsset>> m_MeshAssetCache;
		static std::vector<std::shared_ptr<TextureAsset>> m_TextureAssetCache;
	};
}
