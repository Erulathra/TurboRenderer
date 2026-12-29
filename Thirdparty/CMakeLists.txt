include(CPM)

CPMAddPackage(
  NAME glfw
  GITHUB_REPOSITORY glfw/glfw
  GIT_TAG 3.5.1
  OPTIONS "GLFW_BUILD_EXAMPLES OFF"
          "GLFW_BUILD_TESTS OFF"
          "GLFW_BUILD_DOCS OFF"
)

CPMAddPackage(
  NAME volk
  GITHUB_REPOSITORY zeux/volk
  GIT_TAG vulkan-sdk-1.4.363.0
)

CPMAddPackage(
  NAME VulkanMemoryAllocator
  GITHUB_REPOSITORY GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
  GIT_TAG v3.5.0
  OPTIONS "VMA_BUILD_SAMPLES OFF"
          "VMA_BUILD_DOCUMENTATION OFF"
)

CPMAddPackage(
  NAME DearImGui
  GITHUB_REPOSITORY ocornut/imgui
  GIT_TAG v1.93.1-docking
  DOWNLOAD_ONLY YES
)
add_library(DearImGui STATIC
   ${DearImGui_SOURCE_DIR}/imgui.cpp
   ${DearImGui_SOURCE_DIR}/imgui_draw.cpp
   ${DearImGui_SOURCE_DIR}/imgui_tables.cpp
   ${DearImGui_SOURCE_DIR}/imgui_widgets.cpp
   ${DearImGui_SOURCE_DIR}/imgui_demo.cpp

   ${DearImGui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
   ${DearImGui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)
target_compile_definitions(DearImGui PUBLIC IMGUI_IMPL_VULKAN_USE_VOLK)
set_target_properties(DearImGui PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
target_include_directories(DearImGui PUBLIC ${DearImGui_SOURCE_DIR})


set_target_properties(
	glfw
	volk
	VulkanMemoryAllocator
	DearImGui
	PROPERTIES FOLDER "thirdparty"
)
