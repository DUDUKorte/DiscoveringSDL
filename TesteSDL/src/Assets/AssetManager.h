#pragma once
#include <string>

class Mesh;

namespace LE {
	class AssetManager {
	public:
		static void Init();

		void LoadObjFile(std::string path, Mesh* mesh);
		static std::string OpenObjFileDialog();
		static std::string OpenLuaFileDialog();
		static std::string OpenSaveProjectDialog();
		static std::string OpenLoadProjectDialog();
		static std::string ToRelativeAssetPath(const std::string& rawPath);
	
	private:

	};
}
