#include "imgui.h"

#include "Engine.h"
#include "Graphics.h"
#include "Renderer/Renderer.h"
#include "String.h"

namespace Turbo
{
	void Engine::Init(void* permanent, u64 permanentSize, void* transient, u64 transientSize)
	{
		TURBO_LOG(Log, "Welcome to Turbo::Engine!");
		TURBO_LOG(Log, "Initializing memory. [P: %luMiB, T: %luMiB]", permanentSize / TE_MEBI, transientSize / TE_MEBI);
		persistentMemory.Init(permanent, permanentSize);
		transientMemory.Init(transient, transientSize);

		constexpr u64 ioArenaSize = 128 * TE_MEBI;
		scratchArena.Init(transientMemory.Allocate(ioArenaSize), ioArenaSize);

		nameDB = String::InitNameDB(persistentMemory);
		clocks.Init(this);

		/* Initialize Platform */
		platform = Platform::CreatePlatform(this);
		check(platform);
		platform->Init(this);

		/* Initialize ImGui */
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& imGuiIO = ImGui::GetIO();
		imGuiIO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
		imGuiIO.IniFilename = "Content/Saved/ImGui.ini";

		ImGuiStyle& style = ImGui::GetStyle();
		ImGui::StyleColorsDark(&style);
		style.FrameRounding = 3.f;
		style.GrabRounding = 3.f;
		style.WindowRounding = 3.f;
		style.WindowBorderSize = 0.f;

		/* Initialize GPU */
		gpu = GPUDevice::Create(this);
		gpu->Init(this);
		const UVec2 framebufferSize = platform->GetFrameBufferSize();
		gpu->CreateSwapchain(framebufferSize);
		gpu->ImGuiInit(this);

		/* Initialize graphics */
		graphics = Graphics::Create(this);
		graphics->Init(this, gpu, framebufferSize);

		shouldTick = true;
	}

	void Engine::Shutdown()
	{
		TURBO_LOG(Log, "Shutting down Turbo::Engine.");

		gpu->WaitGPUIdle();

		graphics->Shutdown(this);

		gpu->ImGuiShutdown();
		gpu->Shutdown(this);

		/* ImGui */
		platform->ImGuiPlatformShutdown();
		ImGui::DestroyContext();

		platform->Shutdown();
	}

	bool Engine::Tick()
	{
		platform->Tick(this);
		clocks.Tick(this);

		// NOTE(SS): For now we are rendering on the main thread.
		if (gpu->ShouldRecreateSwapchain())
		{
			const UVec2 framebufferSize = platform->GetFrameBufferSize();
			gpu->RecreateSwapChain(framebufferSize);
			graphics->ResizeFrameBuffer(gpu, framebufferSize);
		}

		/* ImGui */
		{
			gpu->ImGuiNewFrame();
			platform->ImGuiPlatformNewFrame();
			ImGui::NewFrame();
		}

		if (editorMode)
		{
			TickEditor();
		}

		if (gpu->BeginRenderFrame())
		{
			CommandBuffer* cmd = gpu->GetCommandBuffer();
			graphics->Render(this, gpu, cmd);
			gpu->EndRenderFrame();
		}

		return shouldTick;
	}

	void Engine::TickEditor() 
	{
		ImGui::Begin("Turbo");

		ImGui::Text("Welcome in Turbo Renderer!");
		ImGui::LabelText("Time", "%f", clocks.unscaledTimeSeconds);
		ImGui::LabelText("DT", "%f (%4.0f fps)", clocks.unscaledDeltaTime, 1. / clocks.unscaledDeltaTime);
		ImGui::LabelText("AvgDT", "%f (%4.0f fps)", clocks.unscaledSmoothDeltaTime, 1. / clocks.unscaledSmoothDeltaTime);
		
		ImGui::End();
	}

	void Engine::PushEvent(EEventType type, const EventData& eventData)
	{
		// NOTE(SS): For now we don't need event queue. I will just fire event ad hoc.
		OnEvent(type, eventData);
	}

	void Engine::OnEvent(EEventType type, const EventData& data)
	{
		switch (type)
		{
		case EEventType::Sigint:
			TURBO_LOG(Log, "SIGINT signaled. Requesting shutdown.");
			shouldTick = false;
			break;
		case EEventType::WindowClose:
			TURBO_LOG(Log, "Window closed. Requesting shutdown.");
			shouldTick = false;
			break;
		case EEventType::WindowResize:
		{
			const UVec2 newSize = data.windowResize.newWindowSize;
			if (gpu->GetSurfaceSize() != newSize)
			{
				gpu->RequestSwapchainResize();
			}
			break;
		}
#if 0 // Input debugging
		case EEventType::Key:
		{
			MakeInlineStringBuilder(msgBuilder, 512);
			Input::ModsToString(data.key.modifier, msgBuilder);
			msgBuilder.AppendNul();

			TURBO_LOG(
				Log,
				"Keyboard Event: %s, %s, (%s)",
				Input::KeyToString(data.key.key),
				Input::ActionToString(data.key.action),
				msgBuilder.CStr()
			);
			break;
		}
		case EEventType::Scroll:
		{
			TURBO_LOG(Log, "Scroll: (%f, %f)", data.scroll.delta.x, data.scroll.delta.y);
		}
#if 0
		case EEventType::Mouse:
		{
			TURBO_LOG(
				Log,
				"Mouse: Pos(%f, %f) Delta:(%f, %f)",
				data.mouse.position.x,
				data.mouse.position.x,
				data.mouse.delta.x,
				data.mouse.delta.y
			);
			break;
		}
#endif
#endif
		default:
			break;
		}
	}

	void Clocks::Init(Engine* engine) 
	{
		TURBO_LOG(Log, "Initializing clocks. [RT: %luns, M: %luns]", Platform::GetRealTimeClockPrecision(), Platform::GetRelativeClockPrecision());
		*this = {};

		engineStart = Platform::GetRelativeTime();
	}

	void Clocks::Tick(Engine* engine) 
	{
		const u64 currentTime = Platform::GetRelativeTime();
		if (lastTick == 0)
		{
			lastTick = currentTime;
		}

		const u64 deltaEngineStart = currentTime - engineStart;
		const u64 deltaLastTick = currentTime - lastTick;
		
		unscaledTimeSeconds = (fp64)deltaEngineStart * TE_NANO;
		unscaledDeltaTime = (fp64)deltaLastTick * TE_NANO;
		unscaledSmoothDeltaTime = (smoothingFactor * unscaledSmoothDeltaTime) + ((1.f - smoothingFactor) * unscaledDeltaTime);

		// TODO(SS): Implement time scaling
		timeSeconds = unscaledTimeSeconds;
		deltaTime = unscaledDeltaTime;
		smoothDeltaTime = unscaledSmoothDeltaTime;

		lastTick = currentTime;
	}
} // namespace Turbo
