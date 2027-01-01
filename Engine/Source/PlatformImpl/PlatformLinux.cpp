#include "Platform.h"

#include <time.h>
#include <signal.h>

/* Linux API */
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#include "backends/imgui_impl_glfw.h"

#include "volk.h"
#include "GLFW/glfw3.h"

#include "PlatformLinuxHelpers.h"

#include "DataStructures/Arena.h"
#include "Engine.h"
#include "String.h"

#define linuxCtx (static_cast<LinuxPlatformCtx*>(context))
#define GetLinuxCtx(CONTEXT) (static_cast<LinuxPlatformCtx*>(CONTEXT))

namespace Turbo
{
	struct LinuxPlatformCtx
	{
		GLFWwindow* glfwWindow = nullptr;
		Vec2 lastMousePos = {};
	};

	namespace
	{
		// NOTE(SS): this is not thread safe. It only handles main thread signals interrupts.
		static i32 gSignalsStack[128];
		static sig_atomic_t gSignalsStackTop = 0;

		void SignalsHandler(i32 signalId)
		{
			check(gSignalsStackTop + 1 < arrayLen(gSignalsStack));
			gSignalsStack[gSignalsStackTop] = signalId;
			gSignalsStackTop += 1;
		}

		/* GLFW Callbacks */
		void WindowCloseCallback(GLFWwindow* window)
		{
			Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
			engine->PushEvent(EEventType::WindowClose, {});
		}

		void WindowResizeCallback(GLFWwindow* window, i32 width, i32 height)
		{
			Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
			engine->PushEvent(
				EEventType::WindowResize,
				{
					.windowResize = {
						.newWindowSize = engine->platform->GetFrameBufferSize(),
					},
				}
			);
		}

		void KeyCallback(GLFWwindow* window, i32 key, i32 scancode, i32 action, i32 mods)
		{
			Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
			engine->PushEvent(
				EEventType::Key,
				{
					.key = {
						.key = ToTurboKey(key),
						.action = ToTurboKeyAction(action),
						.modifier = ToTurboKeyMod(mods),
					},
				}
			);
		}

		void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
		{
			Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
			engine->PushEvent(
				EEventType::Key,
				{
					.key = {
						.key = ToTurboMouseButton(button),
						.action = ToTurboKeyAction(action),
						.modifier = ToTurboKeyMod(mods),
					},
				}
			);
		}

		void CursorPosCallback(GLFWwindow* window, double posX, double posY)
		{
			Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
			LinuxPlatformCtx* ctx = GetLinuxCtx(engine->platform->context);

			const Vec2 newPos = Vec2(posX, posY);
			const Vec2 oldPos = ctx->lastMousePos;
			const Vec2 delta = newPos - oldPos;
			ctx->lastMousePos = newPos;

			engine->PushEvent(
				EEventType::MouseMove,
				{
					.mouse = {
						.position = newPos,
						.delta = delta,
					},
				}
			);
		}

		void ScrollCallback(GLFWwindow* window, double posX, double posY)
		{
			Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
			engine->PushEvent(
				EEventType::Scroll,
				{
					.scroll{.delta = Vec2(posX, posY)},
				}
			);
		}
	}

	Platform* Platform::CreatePlatform(Engine* engine)
	{
		Platform* platform = engine->persistentMemory.Allocate<Platform>();
		platform->context = engine->persistentMemory.Allocate<LinuxPlatformCtx>();

		return platform;
	};

	void* Platform::AllocateProgramMemory(u64 size)
	{
		return mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	}

	void Platform::Init(Engine* engine) 
	{
		TURBO_LOG(Log, "Initializing Linux Platform.");

		/* Init VOLK */
		TURBO_LOG(Log, "Initializing Volk");
		const VkResult volkInitResult = volkInitialize();
		verifyf(volkInitResult == VK_SUCCESS, "Volk initialization Error: %i", volkInitResult);

		// TODO(SS): Replace with proper flag parsing
		char* turboBackend = getenv("TURBO_BACKEND");
		const bool bRunX11 = turboBackend != nullptr && strcmp(turboBackend, "X11") == 0;

		/* Init GLFW */
		TURBO_LOG(Log, "Initializing GLFW %s", bRunX11 ? "(Forced X11)" : "");
		if (bRunX11)
		{
			glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
		}

		const i32 glfwInitResult = glfwInit();
		verifyf(glfwInitResult == GLFW_TRUE, "GLFW Init Error: %i", glfwInitResult);
		verifyf(glfwVulkanSupported() == GLFW_TRUE, "Vulkan not supported.");

		/* Register signals handlers */
		signal(SIGINT, SignalsHandler);

		/* Create window */
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		linuxCtx->glfwWindow = glfwCreateWindow(1280, 720, "TurboEngine", nullptr, nullptr);
		verify(linuxCtx->glfwWindow != nullptr);
		glfwSetWindowUserPointer(linuxCtx->glfwWindow, engine);

		/* Setup callbacks */
		glfwSetWindowCloseCallback(linuxCtx->glfwWindow, WindowCloseCallback);
		glfwSetWindowSizeCallback(linuxCtx->glfwWindow, WindowResizeCallback);
		glfwSetKeyCallback(linuxCtx->glfwWindow, KeyCallback);
		glfwSetMouseButtonCallback(linuxCtx->glfwWindow, MouseButtonCallback);
		glfwSetCursorPosCallback(linuxCtx->glfwWindow, CursorPosCallback);
		glfwSetScrollCallback(linuxCtx->glfwWindow, ScrollCallback);
	}

	void Platform::Shutdown() 
	{
		TURBO_LOG(Log, "Linux Platform Shutdown.");

		/* Destroy window */
		glfwDestroyWindow(linuxCtx->glfwWindow);

		/* GLFW teardown */
		glfwTerminate();
	}

	void Platform::Tick(Engine* engine) 
	{
		/* Handle signals fired last frame */
		while (gSignalsStackTop > 0)
		{
			--gSignalsStackTop;
			const i32 signal = gSignalsStack[gSignalsStackTop];

			switch (signal)
			{
			case SIGINT:
				engine->PushEvent(EEventType::Sigint, {});
				break;

			default:
				break;
			}
		}

		glfwPollEvents();
	}

	UVec2 Platform::GetFrameBufferSize() 
	{
		i32 x, y;
		glfwGetFramebufferSize(linuxCtx->glfwWindow, &x, &y);
		return {IntCast<u32>(x), IntCast<u32>(y)};
	}

	const char** Platform::GetRequiredVulkanWindowExtensions(u32& extensionsCount)
	{
		return glfwGetRequiredInstanceExtensions(&extensionsCount);
	}

	bool Platform::GetPhysicalDevicePresentationSupport(VkInstance vkInstance, VkPhysicalDevice vkPhysicalDevice, u32 queueFamilyIndex)
	{
		return glfwGetPhysicalDevicePresentationSupport(vkInstance, vkPhysicalDevice, queueFamilyIndex);
	}

	i32 Platform::GetVulkanSurface(VkInstance vkInstance, VkSurfaceKHR& outVkSurface)
	{
		return glfwCreateWindowSurface(vkInstance, linuxCtx->glfwWindow, nullptr, &outVkSurface);
	}

	void Platform::ImGuiPlatformInitForVulkan() 
	{
		ImGui_ImplGlfw_InitForVulkan(linuxCtx->glfwWindow, true);
	}

	void Platform::ImGuiPlatformShutdown() 
	{
		ImGui_ImplGlfw_Shutdown();
	}

	void Platform::ImGuiPlatformNewFrame() 
	{
		ImGui_ImplGlfw_NewFrame();
	}

	u64 Platform::GetRealTimeClockPrecision()
	{
		timespec ts;
		if (clock_getres(CLOCK_REALTIME, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	u64 Platform::GetRelativeClockPrecision()
	{
		timespec ts;
		if (clock_getres(CLOCK_MONOTONIC, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	u64 Platform::GetRealTime()
	{
		timespec ts;
		if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	u64 Platform::GetRelativeTime()
	{
		timespec ts;
		if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	bool Platform::LoadWholeFile(const char* path, Arena& arena, ByteView& outData)
	{
		bool bResult = false;

		if (i32 fileDescriptor = open(path, O_RDONLY);
			fileDescriptor >= 0)
		{
			struct stat statBuffer;
			if (fstat(fileDescriptor, &statBuffer) == 0)
			{
				const u64 fileSize = statBuffer.st_size;
				const u64 bufferSize = AlignSize(statBuffer.st_size, 4);
				if (bufferSize <= arena.Remaining())
				{
					outData.data = (u8*)arena.Allocate(bufferSize);
					outData.size = fileSize;

					if (read(fileDescriptor, outData.data, fileSize) == statBuffer.st_size)
					{
						bResult = true;
					}
				}
			}

			close(fileDescriptor);
		}

		return bResult;
	}

	bool Platform::LoadWholeFileText(const char* path, Arena& arena, StringView& outString) 
	{
		ByteView byteView;
		const bool bResult = LoadWholeFile(path, arena, byteView);
		outString = {.data = (const char*)byteView.data, .size = byteView.size};
		return bResult; 
	}
} // namespace Turbo
