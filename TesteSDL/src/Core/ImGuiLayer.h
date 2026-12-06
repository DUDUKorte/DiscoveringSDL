#pragma once

#include "Core/Layer.h"

namespace LE {
	class ImGuiLayer : public Layer {
	public:
		ImGuiLayer();
		~ImGuiLayer();

		virtual void OnAttatch() override;
		virtual void OnDetach() override;
		virtual void OnImGuiRender() override;

		void Begin();
		void End();
		void SetupCustomEditorStyle(float main_scale);

		float m_Time = 0.0f;
	};
}