#pragma once
#include <SDL3/SDL.h>
#include <glm/glm.hpp>

namespace LE {
	// TODO: Colocar os códigos do SDL aqui
	enum class KeyCode : uint16_t {
		Unknown = 0,
		W, A, S, D, Q, E, R, F,
		Space, Shift, Ctrl, Alt, Tab, Escape, Delete,
		Up, Down, Left, Right,
		F1, F2, F3, F4, F5, F6, F7, F8
	};

	enum class MouseCode : uint8_t {
		Left = 1,
		Middle = 2,
		Right = 3
	};

	class Input {
	public:
		static bool IsKeyPressed(SDL_Scancode key);
		static bool IsMouseButtonPressed(MouseCode button);
		static glm::vec2 GetMousePosition();
	};

}