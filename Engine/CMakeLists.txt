set(ENGINE_TARGET_NAME TurboEngine)

set(SOURCE_FILES
	Source/Engine.cpp
	Source/Input.cpp
	Source/Logging.cpp
	Source/String.cpp
	Source/Graphics.cpp

	Source/Renderer/VulkanRenderer.cpp
	Source/Renderer/VulkanHelpers.cpp

	Source/Assets/Mesh.cpp
	Source/Assets/Texture.cpp
)

# Linux platform implementation
if (${PLATFORM_LINUX})
	list(APPEND SOURCE_FILES Source/PlatformImpl/PlatformLinux.cpp)
endif ()

add_library(${ENGINE_TARGET_NAME} SHARED ${SOURCE_FILES})
target_include_directories(${ENGINE_TARGET_NAME} PUBLIC Include)

target_precompile_headers(${ENGINE_TARGET_NAME} PUBLIC pch.h)

target_link_libraries(${ENGINE_TARGET_NAME} PRIVATE glfw)
target_link_libraries(${ENGINE_TARGET_NAME} PRIVATE volk_headers)
target_link_libraries(${ENGINE_TARGET_NAME} PRIVATE VulkanMemoryAllocator)
target_link_libraries(${ENGINE_TARGET_NAME} PRIVATE DearImGui)
