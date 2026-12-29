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

#include "DataStructures/Arena.h"
#include "Engine.h"
#include "String.h"

#define ToLinuxCtx(CTX) static_cast<LinuxPlatformCtx*>((CTX))

namespace Turbo
{
	struct LinuxPlatformCtx final : public PlatformContext
	{
		GLFWwindow* glfwWindow = nullptr;
	};

	void* AllocateProgramMemory(u64 size)
	{
		return mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	}

	u64 GetRealTimeClockPrecision()
	{
		timespec ts;
		if (clock_getres(CLOCK_REALTIME, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	u64 GetRelativeClockPrecision()
	{
		timespec ts;
		if (clock_getres(CLOCK_MONOTONIC, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	u64 GetRealTime()
	{
		timespec ts;
		if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	u64 GetRelativeTime()
	{
		timespec ts;
		if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
		{
			return ts.tv_sec * (u64)TE_INV_NANO + ts.tv_nsec;
		}

		checkNoEntry();
		return 0;
	}

	bool LoadWholeFile(const char* path, Arena& arena, ByteView& outData)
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
				if (bufferSize <= arena.Size())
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

	bool LoadWholeFileText(const char* path, Arena& arena, StringView& outString) 
	{
		ByteView byteView;
		const bool bResult = LoadWholeFile(path, arena, byteView);
		outString = {.data = (const char*)byteView.data, .size = byteView.size};
		return bResult; 
	}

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
		engine->PushEvent(EventType::WindowClose, {});
	}

	void WindowResizeCallback(GLFWwindow* window, i32 width, i32 height)
	{
		Engine* engine = (Engine*)glfwGetWindowUserPointer(window);
		engine->PushEvent(
			EventType::WindowResize,
			{
				.windowResize = {
					.newWindowSize = GetFrameBufferSize(engine->platformContext),
				},
			}
		);
	}

	PlatformContext* PlatformInit(Engine* engine)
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

		/* Create context */
		LinuxPlatformCtx* ctx = engine->persistentMemory.Allocate<LinuxPlatformCtx>();

		/* Create window */
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		ctx->glfwWindow = glfwCreateWindow(1280, 720, "TurboEngine", nullptr, nullptr);
		verify(ctx->glfwWindow != nullptr);
		glfwSetWindowUserPointer(ctx->glfwWindow, engine);

		/* Setup callbacks */
		glfwSetWindowCloseCallback(ctx->glfwWindow, WindowCloseCallback);
		glfwSetWindowSizeCallback(ctx->glfwWindow, WindowResizeCallback);

		return ctx;
	};

	void PlatformShutdown(PlatformContext* ctx)
	{
		TURBO_LOG(Log, "Linux Platform Shutdown.");
		LinuxPlatformCtx* linuxCtx = ToLinuxCtx(ctx);

		/* Destroy window */
		glfwDestroyWindow(linuxCtx->glfwWindow);

		/* GLFW teardown */
		glfwTerminate();
	}

	void PlatformTick(PlatformContext* ctx, Engine* engine)
	{
		/* Handle signals fired last frame */
		while (gSignalsStackTop > 0)
		{
			--gSignalsStackTop;
			const i32 signal = gSignalsStack[gSignalsStackTop];

			switch (signal)
			{
			case SIGINT:
				engine->PushEvent(EventType::Sigint, {});
				break;

			default:
				break;
			}
		}

		glfwPollEvents();
	}

	UVec2 GetFrameBufferSize(PlatformContext* ctx)
	{
		LinuxPlatformCtx* linuxCtx = ToLinuxCtx(ctx);

		i32 x, y;
		glfwGetFramebufferSize(linuxCtx->glfwWindow, &x, &y);

		return {IntCast<u32>(x), IntCast<u32>(y)};
	}

	i32 GetVulkanSurface(PlatformContext* ctx, VkInstance vkInstance, VkSurfaceKHR& outVkSurface)
	{
		LinuxPlatformCtx* linuxCtx = ToLinuxCtx(ctx);
		return glfwCreateWindowSurface(vkInstance, linuxCtx->glfwWindow, nullptr, &outVkSurface);
	}

	void ImGuiPlatformInitForVulkan(PlatformContext* ctx) 
	{
		LinuxPlatformCtx* linuxCtx = ToLinuxCtx(ctx);
		ImGui_ImplGlfw_InitForVulkan(linuxCtx->glfwWindow, true);
	}

	void ImGuiPlatformShutdown(PlatformContext* ctx) 
	{
		ImGui_ImplGlfw_Shutdown();
	}

	void ImGuiPlatformNewFrame(PlatformContext* ctx) 
	{
		ImGui_ImplGlfw_NewFrame();
	}

	const char** GetRequiredVulkanWindowExtensions(u32& extensionsCount)
	{
		return glfwGetRequiredInstanceExtensions(&extensionsCount);
	}

	bool GetPhysicalDevicePresentationSupport(VkInstance vkInstance, VkPhysicalDevice vkPhysicalDevice, u32 queueFamilyIndex)
	{
		return glfwGetPhysicalDevicePresentationSupport(vkInstance, vkPhysicalDevice, queueFamilyIndex);
	}

} // namespace Turbo
