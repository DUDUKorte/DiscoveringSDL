#pragma once
#include <SDL3/SDL.h>
#include <vector>

namespace LE {
	class AudioEngine {
		
		void PlaySound(const char* filepath, float gain = 0.5f);

		// Audio
		std::vector<SDL_AudioStream*> m_AudioStreams = {};
		SDL_AudioStream* m_MusicStream = nullptr;
		Uint8* m_WavBuffer = nullptr;
		Uint32 m_WavLength = 0;
	};
}