#include "Application.h"
#include "Core/Log.h"
#include "Renderer/Renderer3D.h"
#include "Assets/AssetManager.h"
#include "Scripting/ScriptEngine.h"

// JOLT TEST
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

class broadPhaseLayer : public JPH::BroadPhaseLayerInterface {
	JPH::uint GetNumBroadPhaseLayers() const override { return 2; }
	JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override { if (inLayer == 0) { return JPH::BroadPhaseLayer(0); } else { return JPH::BroadPhaseLayer(1); } }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override { if ((JPH::BroadPhaseLayer::Type)inLayer == 0) { return "NON_MOVING"; } else { return "MOVING"; } }
#endif
};

class filtroFdsGemini : public JPH::ObjectVsBroadPhaseLayerFilter {
	bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
		if (inLayer1 == 0) {
			if (inLayer2 == JPH::BroadPhaseLayer(1)) {
				return true;
			}
			else {
				return false;
			}
		}
		if (inLayer1 == 1) {
			return true;
		}

		return false;
	}
};

class objvsobj : public JPH::ObjectLayerPairFilter {
	bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override {
		if (inObject1 == 0) {
			return inObject2 == 1;
		}
		else if (inObject1 == 1) {
			return true;
		}
	}
};

void RunJoltSanityTest() {
	JPH::RegisterDefaultAllocator();
	JPH::Factory::sInstance = new JPH::Factory();
	JPH::RegisterTypes();

	JPH::TempAllocatorImpl tempAllocator(10*1024*1024);
	JPH::JobSystemThreadPool jobSystem(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::thread::hardware_concurrency() - 1);

	JPH::ObjectLayer layer1 = 0; // non moving
	JPH::ObjectLayer layer2 = 1; // moving

	broadPhaseLayer broadphaselayer = broadPhaseLayer();
	filtroFdsGemini filtro = filtroFdsGemini();
	objvsobj filtroobj = objvsobj();

	JPH::PhysicsSystem physicsSystem = JPH::PhysicsSystem();
	physicsSystem.Init(1024, 0, 1024, 1024, broadphaselayer, filtro, filtroobj);

	JPH::BodyInterface& bodyI = physicsSystem.GetBodyInterface();

	JPH::BodyCreationSettings floorSettings(
		new JPH::BoxShape(JPH::Vec3(100.0f, 1.0f, 100.0f)), // 1. Shape
		JPH::RVec3(0.0f, -1.0f, 0.0f),                      // 2. Posição inicial
		JPH::Quat::sIdentity(),                             // 3. Rotação inicial
		JPH::EMotionType::Static,                           // 4. Tipo de movimento
		0                                          // 5. Layer
	);
	JPH::BodyCreationSettings caralhoDeEsferaSettings(
		new JPH::SphereShape(0.5f), // 1. Shape
		JPH::RVec3(0.0f, 10.0f, 0.0f),                      // 2. Posição inicial
		JPH::Quat::sIdentity(),                             // 3. Rotação inicial
		JPH::EMotionType::Dynamic,                           // 4. Tipo de movimento
		1                                          // 5. Layer
	);
	JPH::BodyID floorId = bodyI.CreateAndAddBody(floorSettings, JPH::EActivation::DontActivate);
	JPH::BodyID esferaId = bodyI.CreateAndAddBody(caralhoDeEsferaSettings, JPH::EActivation::Activate);

	LE_CORE_INFO("JOLT SIM START");
	for (int i = 0; i < 100; i++) {
		physicsSystem.Update(1.0f / 60.0f, 1, &tempAllocator, &jobSystem);
		JPH::RVec3 pos = bodyI.GetCenterOfMassPosition(esferaId);
		LE_CORE_WARN("SPHERE POS: " + std::to_string(pos.GetX()) + " , " + std::to_string(pos.GetY()) + " , " + std::to_string(pos.GetZ()));
	}
	LE_CORE_INFO("JOLT SIM FINISHED");
	
}

namespace LE {
	LeandroApplication* LeandroApplication::s_Instance = nullptr;

	LeandroApplication::LeandroApplication()
	{
		s_Instance = this;

		// Window
		m_Window = new Window();
		m_Window->Show();

		// renderer
		// context
		m_GraphicsContext = new GraphicsContext();
		if (!m_GraphicsContext->Init(m_Window)) {
			// ERROR
		}
		
		LE::Renderer3D::Init();

		// Initialize scripting
		ScriptEngine::Init();
		// Initilialize asset manager
		AssetManager::Init();

		m_ImGuiLayer = new ImGuiLayer();
		PushOverlay(m_ImGuiLayer);
		new_deltaTime = SDL_GetPerformanceCounter();

		RunJoltSanityTest(); // TODO REMOVER APENAS TESTE DA JOLT
	}

	LeandroApplication::~LeandroApplication() {
		m_LayerStack.~LayerStack();

		ScriptEngine::Shutdown();
		AssetManager::Shutdown();
		Renderer3D::Shutdown();
		m_GraphicsContext->Shutdown();
		delete m_GraphicsContext;
		m_Window->Shutdown();
		delete m_Window;

		SDL_Quit();
	}

	//roda a cada frame
	void LeandroApplication::Run()
	{
		// TODO CALCULO DE DELTA TIME TEMPORARIO
		//Calc delta Time
		old_deltaTime = new_deltaTime;
		new_deltaTime = SDL_GetPerformanceCounter();
		deltaTime = (double)((new_deltaTime - old_deltaTime) / (double)SDL_GetPerformanceFrequency());

		
		if (!m_GraphicsContext->BeginFrame()) {
			LE_CORE_ERROR("COMMAND BUFFER ERROR");
			return;
		}

		for (LE::Layer* layer : m_LayerStack) {
			layer->OnUpdate(deltaTime); // TODO ARRUMAR AQUI PRO TIMESTEP
		}

		// ImGUI layer Update
		m_ImGuiLayer->Begin();
		for (Layer* layer : m_LayerStack) {
			layer->OnImGuiRender();
		}

		m_ImGuiLayer->End();
		
		// Window Update
		m_GraphicsContext->EndFrame();
	}

	void LeandroApplication::OnEvent(SDL_Event* event)
	{
		// RESIZE DA JANELA
		if (event->type == SDL_EVENT_WINDOW_RESIZED) {
			LE::LeandroApplication::Get().GetWindow().UpdateSize();
			LE::Renderer3D::UpdateResize();
			return;
		}

		for (auto it = m_LayerStack.end(); it != m_LayerStack.begin();) {
			(*--it)->OnEvent(event);
			// TODO arrumar esse handled no futuro
			//if (event->handled) {
			//	break;
			//}
		}
	}

	void LeandroApplication::PushLayer(LE::Layer* layer) {
		m_LayerStack.PushLayer(layer);
		layer->OnAttatch();
	}

	void LeandroApplication::PushOverlay(LE::Layer* overlay) {
		m_LayerStack.PushOverlay(overlay);
		overlay->OnAttatch();
	}

}