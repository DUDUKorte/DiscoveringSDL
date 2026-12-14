#pragma once
#include <string>
#include <memory>
#include "MeshAsset.h"

class Mesh;

namespace LE {
	class AssetManager {
	public:
		static void Init();
		static void Shutdown();

		static std::shared_ptr<MeshAsset> LoadMesh(std::string path);

		static std::string OpenObjFileDialog();
		static std::string OpenLuaFileDialog();
		static std::string OpenSaveProjectDialog();
		static std::string OpenLoadProjectDialog();
		static std::string ToRelativeAssetPath(const std::string& rawPath);

	private:
		static void LoadObjFile(std::string path, std::shared_ptr<LE::MeshAsset> mesh);
		static std::vector<std::string> split(const std::string& str, char delim);
	
	private:
		static std::vector<std::shared_ptr<MeshAsset>> m_MeshAssetCache;
	};
}
