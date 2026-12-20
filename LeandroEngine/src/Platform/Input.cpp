#include "Input.h"

bool LE::Input::IsKeyPressed(SDL_Scancode key)
{
	int numkeys = 0;
	const bool* keystate = SDL_GetKeyboardState(&numkeys);
	return keystate[key];
}

bool LE::Input::IsMouseButtonPressed(MouseCode button)
{
	return false;
}

glm::vec2 LE::Input::GetMousePosition()
{
	return glm::vec2(0.0f);
}

