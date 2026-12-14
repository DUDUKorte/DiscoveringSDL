#pragma once
#include <string>

namespace LE {
	class Scene;

	class SceneSerializer {
	public:
		static bool Serialize(Scene* scene, const std::string& filepath);
		static bool Deserialize(Scene* scene, const std::string& filepath);
	};
}
