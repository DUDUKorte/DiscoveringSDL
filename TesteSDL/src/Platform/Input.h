#pragma once
#include <SDL3/SDL.h>

namespace LE {
	class Input {
	public:
		static bool GetIsKeyPressed(SDL_Scancode ScanCode);
	};
}
