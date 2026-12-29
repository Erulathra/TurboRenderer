#pragma once

/* Real platform implementation */
#if PLATFORM_LINUX
#include "PlatformImpl/PlatformLinux.h"
#endif // PLATFORM_LINUX

#include "Math/Vector.h"

struct VkInstance_T;
struct VkPhysicalDevice_T;
struct VkSurfaceKHR_T;

namespace Turbo
{
	// ##################################################################################
	//                                 Platform handling
	// ##################################################################################

	struct Arena;
	struct Engine;

	struct Platform 
	{
		void* context = nullptr;

		/* Returns pointer to allocated context */
		static Platform* CreatePlatform(Engine* engine);
		static void* AllocateProgramMemory(u64 size);

		void Init(Engine* engine);
		void Shutdown();
		void Tick(Engine* engine);

		/* Window */
		UVec2 GetFrameBufferSize();

		/* Vulkan */
		static const char** GetRequiredVulkanWindowExtensions(u32& extensionsCount);
		static bool GetPhysicalDevicePresentationSupport(VkInstance_T* vkInstance, VkPhysicalDevice_T* vkPhysicalDevice, u32 queueFamilyIndex);
		i32 GetVulkanSurface(VkInstance_T* vkInstance, VkSurfaceKHR_T*& outVkSurface);

		/* ImGUI */
		void ImGuiPlatformInitForVulkan();
		void ImGuiPlatformShutdown();
		void ImGuiPlatformNewFrame();

		/* Time (all returns in nanoseconds) */
		static u64 GetRealTimeClockPrecision();
		static u64 GetRelativeClockPrecision();
		static u64 GetRealTime();
		static u64 GetRelativeTime();

		/* File */
		static bool LoadWholeFile(const char* path, Arena& arena, ByteView& outData);
		static bool LoadWholeFileText(const char* path, Arena& arena, struct StringView& outString);
	};


	// ##################################################################################
	//                                   Common memory
	// ##################################################################################

	template <typename T>
	constexpr T Align4(T value) { return (T)(((iPtr)value + 3) & ~3); }

	template <typename T>
	constexpr T Align16(T value) { return (T)(((iPtr)value + 15) & ~15); }

	FORCEINLINE u64 AlignSize(u64 value, u64 alignment)
	{
		check(IsPowerOfTwo(alignment));
		return (value + alignment - 1) & ~(alignment - 1);
	}
} // namespace Turbo
