#include "AssetManager.h"
#include <Core/Log.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#endif
#include <filesystem>

void LE::AssetManager::Init()
{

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
