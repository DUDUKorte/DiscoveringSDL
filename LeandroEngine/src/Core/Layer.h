#pragma once
#include <string>

union SDL_Event;
namespace LE {
	class Layer {
	public:
		Layer(const std::string& name = "Layer");
		virtual ~Layer();

		virtual void OnAttatch() {}
		virtual void OnDetach() {}
		virtual void OnUpdate(float  deltaTime) {}
		virtual void OnEvent(SDL_Event* event) {}
		virtual void OnImGuiRender() {}

		inline const std::string& GetName() const { return m_DebugName; }
	protected:
		std::string m_DebugName;
	};
}