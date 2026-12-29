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

		TURBO_LOG(Log, "Initializing clocks. [RT: %luns, M: %luns]", GetRealTimeClockPrecision(), GetRelativeClockPrecision());
		NameDB = String::InitNameDB(persistentMemory);

		/* Initialize Platform */
		platformContext = PlatformInit(this);
		check(platformContext);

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
		const UVec2 framebufferSize = GetFrameBufferSize(platformContext);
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
		ImGuiPlatformShutdown(platformContext);
		ImGui::DestroyContext();

		PlatformShutdown(platformContext);
	}

	bool Engine::Tick()
	{
		PlatformTick(platformContext, this);

		// NOTE(SS): For now we are rendering on the main thread.
		if (gpu->ShouldRecreateSwapchain())
		{
			const UVec2 framebufferSize = GetFrameBufferSize(platformContext);
			gpu->RecreateSwapChain(framebufferSize);
			graphics->ResizeFrameBuffer(gpu, framebufferSize);
		}

		/* ImGui */
		{
			gpu->ImGuiNewFrame();
			ImGuiPlatformNewFrame(platformContext);
			ImGui::NewFrame();
		}

		/* TODO(SS): Remove me */
		ImGui::ShowDemoWindow();

		if (gpu->BeginRenderFrame())
		{
			CommandBuffer* cmd = gpu->GetCommandBuffer();
			graphics->Render(gpu, cmd);
			gpu->EndRenderFrame();
		}

		return shouldTick;
	}

	void Engine::PushEvent(EventType type, const EventData& eventData)
	{
		// NOTE(SS): For now we don't need event queue. I will just fire event ad hoc.
		OnEvent(type, eventData);
	}

	void Engine::OnEvent(EventType type, const EventData& eventData)
	{
		switch (type)
		{
		case EventType::Sigint:
			TURBO_LOG(Log, "SIGINT signaled. Requesting shutdown.");
			shouldTick = false;
			break;
		case EventType::WindowClose:
			TURBO_LOG(Log, "Window closed. Requesting shutdown.");
			shouldTick = false;
			break;
		case EventType::WindowResize:
			{
				const UVec2 newSize = eventData.windowResize.newWindowSize;
				if (gpu->GetSurfaceSize() != newSize)
				{
					gpu->RequestSwapchainResize();
				}
				break;
			}
		default:
			break;
		}
	}
} // namespace Turbo
