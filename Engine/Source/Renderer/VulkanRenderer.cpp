#include "Renderer/Renderer.h"

#include "DataStructures/Stack.h"
#include "ResourcePool.h"
#include "VulkanHelpers.h"

#define VOLK_IMPLEMENTATION
#include "volk.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wnullability-completeness"
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#include "vk_mem_alloc.h"
#pragma clang diagnostic pop

#include "backends/imgui_impl_vulkan.h"

#include "Engine.h"

#define WITH_DEBUG_RENDERING_FEATURES TURBO_DEVELOPMENT

/* Macros */
#define gpuCtx (static_cast<DeviceContext*>(context))
#define GetGpuCtx(CONTEXT) (static_cast<DeviceContext*>(CONTEXT))
#define cmdCtx (static_cast<CommandBufferContext*>(context))
#define GetCmdCtx(CONTEXT) (static_cast<CommandBufferContext*>(CONTEXT))

#define vkCheck(EXPRESSION)                                                                                            \
	do                                                                                                                  \
	{                                                                                                                   \
		VkResult _result = (EXPRESSION);                                                                                 \
		verifyf(_result == VK_SUCCESS, "[%s] Vulkan error: %i", #EXPRESSION, _result);                                   \
	} while (false)

namespace Turbo
{
	// ##################################################################################
	//                                Internal Constants
	// ##################################################################################
	enum BindingIdx : u32
	{
		BindingIdx_SampledImage,
		BindingIdx_StorageImage,
		BindingIdx_Sampler,

		BindingIdx_Num
	};

	constexpr StringView shaderBasePath = LiteralStringView("Content/Shaders");
	constexpr StringView shaderSuffix = LiteralStringView(".spv");

	constexpr u64 maxPushConstantsSize = 256;

	// ##################################################################################
	//                              Internal Resource Data
	// ##################################################################################

	struct IntTexture
	{
		VkImage vkImage = nullptr;
		VkImageView vkImageView = nullptr;
		VmaAllocation vmaAllocation = nullptr;
	};

	struct IntSampler
	{
		VkSampler vkSampler = nullptr;
	};

	struct IntBuffer
	{
		VkBuffer vkBuffer = nullptr;
		VmaAllocation vmaAllocation = nullptr;
	};

	struct IntPipeline
	{
		VkPipeline vkPipeline = nullptr;
	};

	// ##################################################################################
	//                             Internal Data structures
	// ##################################################################################

	struct DestroyQueue
	{
		TStaticStack<THandle<Texture>, Renderer::maxTextures> texturesToDestroy;
		TStaticStack<THandle<Sampler>, Renderer::maxSamplers> samplerToDestroy;
		TStaticStack<THandle<Buffer>, Renderer::maxBuffers> buffersToDestroy;
		TStaticStack<THandle<Pipeline>, Renderer::maxPipelines> pipelinesToDestroy;
	};

	struct DeviceContext
	{
		VkInstance vkInstance = nullptr;
		VkPhysicalDevice vkPhysicalDevice = nullptr;
		VkDevice vkDevice = nullptr;
		VkCommandPool vkCommandPool = nullptr;

		u32 graphicsQueueFamily = 0;
		VkQueue vkGraphicsQueue = nullptr;

		VkSurfaceKHR vkSurface = nullptr;
		VkSwapchainKHR vkSwapchain = nullptr;
		bool bSwapchainRecreateRequested = false;

		TStaticStack<THandle<Texture>, Renderer::maxFramesInFlight> swapchainImages;

		VmaAllocator vmaAllocator = {};

		Arena ShaderCompilerArena = {};

#if WITH_DEBUG_RENDERING_FEATURES
		VkDebugUtilsMessengerEXT vkDebugUtilsMessenger = nullptr;
#endif // WITH_DEBUG_RENDERING_FEATURES

		/* Frame in flight */
		u64 frameIdx = 0;
		u64 frameInFlightIdx = 0;
		u32 swapChainImageIdx = 0;

		CommandBuffer frameCommandBuffers[Renderer::maxFramesInFlight];
		VkFence vkFrameFences[Renderer::maxFramesInFlight];
		VkSemaphore vkImageAcquireSemaphores[Renderer::maxFramesInFlight];
		VkSemaphore vkRenderCompleteSemaphores[Renderer::maxFramesInFlight];

		/* Immediate submit */
		CommandBuffer immediateCommandBuffer;
		VkFence vkImmediateFence;

		/* Resources */
		TResourcePool<Texture, IntTexture, Renderer::maxTextures> texturePool;
		TResourcePool<Sampler, IntSampler, Renderer::maxSamplers> samplerPool;
		TResourcePool<Buffer, IntBuffer, Renderer::maxBuffers> bufferPool;
		TResourcePool<Pipeline, IntPipeline, Renderer::maxPipelines> pipelinePool;

		DestroyQueue perFrameDestroyQueues[Renderer::maxFramesInFlight];

		/* Bindless */
		VkPipelineLayout vkBindlessPipelineLayout = nullptr;
		VkDescriptorSetLayout vkBindlessSetLayout = nullptr;
		THandle<Buffer> descriptorBuffer = {};
		DeviceSize bindingOffsets[BindingIdx_Num];
		DeviceSize descriptorSizes[BindingIdx_Num];

		u32 descriptorBufferAlignment = 0;
	};

	struct CommandBufferContext
	{
		VkCommandBuffer vkCmd = nullptr;
	};

	// ##################################################################################
	//                                 Helper Functions
	// ##################################################################################

	VkBool32 DebugUtilsMessengerCallback(
		VkDebugUtilsMessageSeverityFlagBitsEXT severity,
		VkDebugUtilsMessageTypeFlagsEXT type,
		const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
		void* userData
	)
	{
		MakeInlineStringBuilder(stringBuilder, 1024);
		FlagsToString(stringBuilder, type);
		const StringView typeString = stringBuilder.Build(0);

		switch (severity)
		{
		case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
		case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
			break;
		case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
			TURBO_LOG(Warning, "[Vulkan Validation][" SV_FMT "] %s", SV_ARG(typeString), callbackData->pMessage);
			DEBUG_BREAK();
			break;
		case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
			TURBO_LOG(Error, "[Vulkan Validation][" SV_FMT "] %s", SV_ARG(typeString), callbackData->pMessage);
			DEBUG_BREAK();
			break;
			invalidDefaultCase;
		}

		return VK_FALSE;
	}

	void SetResourceName(VkDevice device, VkObjectType type, void* handle, const char* name)
	{
#if WITH_DEBUG_RENDERING_FEATURES
		const VkDebugUtilsObjectNameInfoEXT nameInfo = {
			.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
			.objectType = type,
			.objectHandle = (u64)handle,
			.pObjectName = name,
		};
		vkSetDebugUtilsObjectNameEXT(device, &nameInfo);
#endif // WITH_DEBUG_RENDERING_FEATURES
	}

	u8* GetDescriptorBufferAddr(DeviceContext* ctx)
	{
		const Buffer* buffer = ctx->bufferPool.Get(ctx->descriptorBuffer);
		check(buffer);

		return (u8*)buffer->mappedAddress;
	}

	DestroyQueue& GetCurrentFrameDestroyQueue(DeviceContext* ctx)
	{
		return ctx->perFrameDestroyQueues[ctx->frameInFlightIdx];
	}

	CommandBuffer CreateCommandBuffer(Arena& arena, GPUDevice* gpu)
	{
		CommandBuffer result = {};
		result.gpu = gpu;
		result.context = arena.Allocate<CommandBufferContext>();

		DeviceContext* gpuContext = GetGpuCtx(gpu->context);
		CommandBufferContext* cmdContext = GetCmdCtx(result.context);

		const VkCommandBufferAllocateInfo commandBufferAI = {
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = gpuContext->vkCommandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1,
		};

		vkCheck(vkAllocateCommandBuffers(gpuContext->vkDevice, &commandBufferAI, &cmdContext->vkCmd));

		return result;
	}

	void BeginCommandBuffer(CommandBuffer& commandBuffer)
	{
		CommandBufferContext* cmdContext = GetCmdCtx(commandBuffer.context);
		DeviceContext* gpuContext = GetGpuCtx(commandBuffer.gpu->context);

		/* Reset and begin cmd */
		{
			vkCheck(vkResetCommandBuffer(cmdContext->vkCmd, 0));

			const VkCommandBufferBeginInfo beginInfo = {
				.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
				.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
			};
			vkCheck(vkBeginCommandBuffer(cmdContext->vkCmd, &beginInfo));
		}

		/* Bind bindless descriptors */
		{
			const Buffer* descriptorBuffer = gpuContext->bufferPool.Get(gpuContext->descriptorBuffer);
			check(descriptorBuffer);

			const VkDescriptorBufferBindingInfoEXT bindingInfo = {
				.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_BUFFER_BINDING_INFO_EXT,
				.address = descriptorBuffer->bindlessIndex,
				.usage = VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT | VK_BUFFER_USAGE_SAMPLER_DESCRIPTOR_BUFFER_BIT_EXT,
			};
			vkCmdBindDescriptorBuffersEXT(cmdContext->vkCmd, 1, &bindingInfo);

			u32 index = 0;
			VkDeviceSize offset = 0;
			vkCmdSetDescriptorBufferOffsetsEXT(
				cmdContext->vkCmd,
				VK_PIPELINE_BIND_POINT_GRAPHICS,
				gpuContext->vkBindlessPipelineLayout,
				0,
				1,
				&index,
				&offset
			);

			vkCmdSetDescriptorBufferOffsetsEXT(
				cmdContext->vkCmd,
				VK_PIPELINE_BIND_POINT_COMPUTE,
				gpuContext->vkBindlessPipelineLayout,
				0,
				1,
				&index,
				&offset
			);
		}
	}

	void EndCommandBuffer(CommandBuffer& commandBuffer)
	{
		commandBuffer.boundPipeline = {};

		CommandBufferContext* cmdContext = GetCmdCtx(commandBuffer.context);
		vkCheck(vkEndCommandBuffer(cmdContext->vkCmd));
	}

	VkShaderModuleCreateInfo* LoadShader(Arena& arena, Name path)
	{
		/* Make string path */
		MakeInlineStringBuilder(pathBuilder, 1024);
		pathBuilder.AppendString(shaderBasePath);
		pathBuilder.AppendChar('/');
		pathBuilder.AppendString(path.stringLookUp);
		pathBuilder.AppendString(shaderSuffix);
		pathBuilder.AppendNul();

		/* Load compiled binary */
		ByteView loadedFile = {};
		check(Platform::LoadWholeFile(pathBuilder.CStr(), arena, loadedFile));

		/* Create shader module */
		VkShaderModuleCreateInfo* shaderModuleCI = arena.Allocate<VkShaderModuleCreateInfo>();
		*shaderModuleCI = {
			.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
			.codeSize = AlignSize(loadedFile.size, 4),
			.pCode = (u32*)loadedFile.data,
		};

		return shaderModuleCI;
	}

	// ##################################################################################
	//                                    GPUDevice
	// ##################################################################################

	GPUDevice* GPUDevice::Create(Engine* engine) { return engine->persistentMemory.Allocate<GPUDevice>(); }

	void GPUDevice::Init(Engine* engine)
	{
		context = engine->persistentMemory.Allocate<DeviceContext>();
		gpuCtx->texturePool.Init();
		gpuCtx->samplerPool.Init();
		gpuCtx->bufferPool.Init();
		gpuCtx->pipelinePool.Init();

		/* Create vulkan instance */
		{
			/* Extensions names */
			TStaticStack<const char*, 32> instanceExtensions;
			u32 numWindowExtensions = 0;
			const char** windowExtensionsNames = Platform::GetRequiredVulkanWindowExtensions(numWindowExtensions);
			for (u32 i = 0; i < numWindowExtensions; ++i)
			{
				instanceExtensions.Push(windowExtensionsNames[i]);
			}

#if WITH_DEBUG_RENDERING_FEATURES
			instanceExtensions.Push(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif // WITH_DEBUG_RENDERING_FEATURES

			/* Layers names */
			const char* enabledLayers[] = {
#if WITH_DEBUG_RENDERING_FEATURES
				"VK_LAYER_KHRONOS_validation",
#endif // WITH_DEBUG_RENDERING_FEATURES
			};

			const VkApplicationInfo vkAppInfo = {
				.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
				.apiVersion = VK_API_VERSION_1_3,
			};

			const VkInstanceCreateInfo instanceCI = {
				.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
				.pApplicationInfo = &vkAppInfo,
				.enabledLayerCount = arrayLen(enabledLayers),
				.ppEnabledLayerNames = enabledLayers,
				.enabledExtensionCount = instanceExtensions.size,
				.ppEnabledExtensionNames = instanceExtensions.data,
			};

			vkCheck(vkCreateInstance(&instanceCI, nullptr, &gpuCtx->vkInstance));
			volkLoadInstance(gpuCtx->vkInstance);
			TURBO_LOG(Log, "Vulkan instance created.");

#if WITH_DEBUG_RENDERING_FEATURES
			/* Initialize debug messenger */
			const VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCI = {
				.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
				.messageSeverity
				= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
				.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
								 | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT
								 | VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT,
				.pfnUserCallback = DebugUtilsMessengerCallback,
				.pUserData = nullptr,
			};

			vkCheck(vkCreateDebugUtilsMessengerEXT(
				gpuCtx->vkInstance, &debugUtilsMessengerCI, nullptr, &gpuCtx->vkDebugUtilsMessenger
			));

			TURBO_LOG(Log, "Debug messenger created.");
#endif // WITH_DEBUG_RENDERING_FEATURES
		}

		/* Select best physical device */
		{
			u32 deviceCount = 4;
			VkPhysicalDevice physicalDevices[deviceCount];
			vkCheck(vkEnumeratePhysicalDevices(gpuCtx->vkInstance, &deviceCount, physicalDevices));
			verify(deviceCount > 0);

			gpuCtx->vkPhysicalDevice = physicalDevices[0];

			VkPhysicalDevice discreteGPU = nullptr;
			VkPhysicalDevice integratedGPU = nullptr;

			for (u32 deviceId = 0; deviceId < deviceCount; ++deviceId)
			{
				VkPhysicalDeviceProperties2 deviceProperties = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
				vkGetPhysicalDeviceProperties2(physicalDevices[deviceId], &deviceProperties);

				switch (deviceProperties.properties.deviceType)
				{
				case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
					discreteGPU = physicalDevices[deviceId];
					break;
				case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
					integratedGPU = physicalDevices[deviceId];
					break;
				default:
					break;
				}
			}

			if (discreteGPU)
			{
				gpuCtx->vkPhysicalDevice = discreteGPU;
			}
			else if (integratedGPU)
			{
				gpuCtx->vkPhysicalDevice = integratedGPU;
			}

			VkPhysicalDeviceDescriptorBufferPropertiesEXT descriptorBufferProperties = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_PROPERTIES_EXT,
			};
			VkPhysicalDeviceProperties2 deviceProperties = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
				.pNext = &descriptorBufferProperties,
			};
			vkGetPhysicalDeviceProperties2(gpuCtx->vkPhysicalDevice, &deviceProperties);

			/* Cache properties */
			gpuCtx->descriptorBufferAlignment = descriptorBufferProperties.descriptorBufferOffsetAlignment;
			gpuCtx->descriptorSizes[BindingIdx_SampledImage] = descriptorBufferProperties.sampledImageDescriptorSize;
			gpuCtx->descriptorSizes[BindingIdx_StorageImage] = descriptorBufferProperties.storageImageDescriptorSize;
			gpuCtx->descriptorSizes[BindingIdx_Sampler] = descriptorBufferProperties.samplerDescriptorSize;

			TURBO_LOG(Log, "Selected device: %s", deviceProperties.properties.deviceName);
		}

		/* Select queue family */
		{
			u32 numQueueFamilies = 16;
			VkQueueFamilyProperties queueFamilyProperties[numQueueFamilies];
			vkGetPhysicalDeviceQueueFamilyProperties(gpuCtx->vkPhysicalDevice, &numQueueFamilies, queueFamilyProperties);

			bool queueFamilyFound = false;

			for (u32 i = 0; i < numQueueFamilies; ++i)
			{
				const VkQueueFamilyProperties& queueFamilyProps = queueFamilyProperties[i];
				if (queueFamilyProps.queueFlags & VK_QUEUE_GRAPHICS_BIT)
				{
					gpuCtx->graphicsQueueFamily = i;
					queueFamilyFound = true;
					break;
				}
			}
			verify(queueFamilyFound);
			verify(Platform::GetPhysicalDevicePresentationSupport(
				gpuCtx->vkInstance, gpuCtx->vkPhysicalDevice, gpuCtx->graphicsQueueFamily
			));
		}

		/* Create device */
		{
			LiteralString deviceExtensions[] = {
				VK_KHR_SWAPCHAIN_EXTENSION_NAME,
				VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME,
				VK_KHR_MAINTENANCE_5_EXTENSION_NAME,
				VK_KHR_SHADER_RELAXED_EXTENDED_INSTRUCTION_EXTENSION_NAME,
			};

			const fp32 queuePriorities[] = {1.f};
			const VkDeviceQueueCreateInfo queueCI = {
				.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
				.queueFamilyIndex = gpuCtx->graphicsQueueFamily,
				.queueCount = arrayLen(queuePriorities),
				.pQueuePriorities = queuePriorities,
			};

			VkPhysicalDeviceFeatures vk10Features = {
				.fillModeNonSolid = true,
				.samplerAnisotropy = true,
				.shaderInt64 = true,
			};

			VkPhysicalDeviceVulkan12Features vk12Features = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
				.descriptorIndexing = true,
				.shaderUniformBufferArrayNonUniformIndexing = true,
				.shaderSampledImageArrayNonUniformIndexing = true,
				.shaderStorageImageArrayNonUniformIndexing = true,
				.descriptorBindingPartiallyBound = true,
				.descriptorBindingVariableDescriptorCount = true,
				.runtimeDescriptorArray = true,
				.scalarBlockLayout = true,
				.bufferDeviceAddress = true,
			};

			VkPhysicalDeviceVulkan13Features vk13Features = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
				.pNext = &vk12Features,
				.synchronization2 = true,
				.dynamicRendering = true,
			};

			VkPhysicalDeviceDescriptorBufferFeaturesEXT vkDescriptorBufferFeatures = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT,
				.pNext = &vk13Features,
				.descriptorBuffer = true,
				.descriptorBufferCaptureReplay = WITH_DEBUG_RENDERING_FEATURES,
			};

			VkPhysicalDeviceMaintenance5Features vkMaintenance5Features = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES,
				.pNext = &vkDescriptorBufferFeatures,
				.maintenance5 = true,
			};

			VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR relaxedInstructionFeatures = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR,
				.pNext = &vkMaintenance5Features,
				.shaderRelaxedExtendedInstruction = true,
			};

			VkPhysicalDeviceMeshShaderFeaturesEXT meshShaderFeatures = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT,
				.pNext = &relaxedInstructionFeatures,
				.taskShader = true,
				.meshShader = true,
			};

			VkPhysicalDeviceRayTracingPipelineFeaturesKHR rayTracingPipelineFeatures = {
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR,
				.pNext = &meshShaderFeatures,
				.rayTracingPipeline = true,
			};

			const VkDeviceCreateInfo deviceCI
				= {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
					.pNext = &rayTracingPipelineFeatures,
					.queueCreateInfoCount = 1,
					.pQueueCreateInfos = &queueCI,
					.enabledExtensionCount = arrayLen(deviceExtensions),
					.ppEnabledExtensionNames = deviceExtensions,
					.pEnabledFeatures = &vk10Features};

			vkCheck(vkCreateDevice(gpuCtx->vkPhysicalDevice, &deviceCI, nullptr, &gpuCtx->vkDevice));
			volkLoadDevice(gpuCtx->vkDevice);

			vkGetDeviceQueue(gpuCtx->vkDevice, gpuCtx->graphicsQueueFamily, 0, &gpuCtx->vkGraphicsQueue);

			TURBO_LOG(Log, "Vulkan logical device created.");
		}

		/* Obtain Surface */
		{
			vkCheck((VkResult)engine->platform->GetVulkanSurface(gpuCtx->vkInstance, gpuCtx->vkSurface));
		}

		/* Init VMA */
		{
			VmaAllocatorCreateInfo createInfo = {
				.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
				.physicalDevice = gpuCtx->vkPhysicalDevice,
				.device = gpuCtx->vkDevice,
				.instance = gpuCtx->vkInstance,
				.vulkanApiVersion = VK_API_VERSION_1_3,
			};

			VmaVulkanFunctions vmaVulkanFunctions = {};
			vmaImportVulkanFunctionsFromVolk(&createInfo, &vmaVulkanFunctions);
			createInfo.pVulkanFunctions = &vmaVulkanFunctions;

			vkCheck(vmaCreateAllocator(&createInfo, &gpuCtx->vmaAllocator));
			TURBO_LOG(Log, "VMA Allocator created.");
		}

		/* Init command pool */
		{
			const VkCommandPoolCreateInfo commandPoolCI = {
				.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
				.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
			};
			vkCheck(vkCreateCommandPool(gpuCtx->vkDevice, &commandPoolCI, nullptr, &gpuCtx->vkCommandPool));
		}

		/* Init immediate command buffer */
		{
			const VkFenceCreateInfo fenceCI = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
			vkCheck(vkCreateFence(gpuCtx->vkDevice, &fenceCI, nullptr, &gpuCtx->vkImmediateFence));

			gpuCtx->immediateCommandBuffer = CreateCommandBuffer(engine->persistentMemory, this);
		}

		/* Init per frame in flight data */
		{

			const VkFenceCreateInfo fenceCI = {
				.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
				.flags = VK_FENCE_CREATE_SIGNALED_BIT,
			};

			const VkSemaphoreCreateInfo semaphoreCI = {
				.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
			};

			for (u32 i = 0; i < Renderer::maxFramesInFlight; ++i)
			{
				vkCheck(vkCreateFence(gpuCtx->vkDevice, &fenceCI, nullptr, &gpuCtx->vkFrameFences[i]));
				vkCheck(vkCreateSemaphore(gpuCtx->vkDevice, &semaphoreCI, nullptr, &gpuCtx->vkImageAcquireSemaphores[i]));
				vkCheck(vkCreateSemaphore(gpuCtx->vkDevice, &semaphoreCI, nullptr, &gpuCtx->vkRenderCompleteSemaphores[i]));

				gpuCtx->frameCommandBuffers[i] = CreateCommandBuffer(engine->persistentMemory, this);
			}
		}

		/* Shader compiler */
		{
			constexpr u64 ShaderCompilerArenaSize = 8 * TE_MEBI;
			gpuCtx->ShaderCompilerArena
				= Arena::Create(engine->transientMemory.Allocate(ShaderCompilerArenaSize), ShaderCompilerArenaSize);
		}

		/* Bindless */
		{
			/* Create layout */
			TStaticStack<VkDescriptorSetLayoutBinding, BindingIdx_Num> bindings;
			bindings.Push({
				.binding = BindingIdx_SampledImage,
				.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
				.descriptorCount = Renderer::maxTextures,
				.stageFlags = VK_SHADER_STAGE_ALL,
			});
			bindings.Push({
				.binding = BindingIdx_StorageImage,
				.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
				.descriptorCount = Renderer::maxTextures,
				.stageFlags = VK_SHADER_STAGE_ALL,
			});
			bindings.Push({
				.binding = BindingIdx_Sampler,
				.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
				.descriptorCount = Renderer::maxSamplers,
				.stageFlags = VK_SHADER_STAGE_ALL,
			});

			VkDescriptorBindingFlags bindingFlagsArray[BindingIdx_Num];
			for (u32 i = 0; i < BindingIdx_Num; ++i)
			{
				bindingFlagsArray[i] = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
			}

			const VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsCI = {
				.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
				.bindingCount = BindingIdx_Num,
				.pBindingFlags = bindingFlagsArray,
			};

			const VkDescriptorSetLayoutCreateInfo setLayoutCI = {
				.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
				.pNext = &bindingFlagsCI,
				.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT,
				.bindingCount = bindings.size,
				.pBindings = bindings.data,
			};

			vkCheck(vkCreateDescriptorSetLayout(gpuCtx->vkDevice, &setLayoutCI, nullptr, &gpuCtx->vkBindlessSetLayout));

			/* Create pipeline layout */
			const VkPushConstantRange pushConstantRange = {
				.stageFlags = VK_SHADER_STAGE_ALL,
				.size = maxPushConstantsSize,
			};

			const VkPipelineLayoutCreateInfo pipelineLayoutCI
				= {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
					.setLayoutCount = 1,
					.pSetLayouts = &gpuCtx->vkBindlessSetLayout,
					.pushConstantRangeCount = 1,
					.pPushConstantRanges = &pushConstantRange};

			vkCheck(
				vkCreatePipelineLayout(gpuCtx->vkDevice, &pipelineLayoutCI, nullptr, &gpuCtx->vkBindlessPipelineLayout)
			);

			/* Allocate buffer */
			DeviceSize bufferSize = 0;
			vkGetDescriptorSetLayoutSizeEXT(gpuCtx->vkDevice, gpuCtx->vkBindlessSetLayout, &bufferSize);
			bufferSize = AlignSize(bufferSize, gpuCtx->descriptorBufferAlignment);

			/* Create descriptor buffers */
			gpuCtx->descriptorBuffer = CreateBuffer({
				.flags = EBufFlags::DescriptorBuffer | EBufFlags::CreateMapped,
				.size = bufferSize,
				.minAlignment = gpuCtx->descriptorBufferAlignment,
				.name = Name("DescriptorBuffer"),
			});

			/* Cache binding offsets */
			for (u32 bindingIdx = 0; bindingIdx < BindingIdx_Num; ++bindingIdx)
			{
				vkGetDescriptorSetLayoutBindingOffsetEXT(
					gpuCtx->vkDevice, gpuCtx->vkBindlessSetLayout, bindingIdx, &gpuCtx->bindingOffsets[bindingIdx]
				);
			}
		}
	}

	void GPUDevice::Shutdown(Engine* engine)
	{
		/* Destroy bindless */
		{
			vkDestroyPipelineLayout(gpuCtx->vkDevice, gpuCtx->vkBindlessPipelineLayout, nullptr);
			vkDestroyDescriptorSetLayout(gpuCtx->vkDevice, gpuCtx->vkBindlessSetLayout, nullptr);
			Destroy(gpuCtx->descriptorBuffer);
		}

		for (u32 i = 0; i < Renderer::maxFramesInFlight; ++i)
		{
			FlushDestroyQueue(i);
		}

		/* Destroy per frame data */
		for (u32 i = 0; i < Renderer::maxFramesInFlight; ++i)
		{
			vkDestroyFence(gpuCtx->vkDevice, gpuCtx->vkFrameFences[i], nullptr);
			vkDestroySemaphore(gpuCtx->vkDevice, gpuCtx->vkImageAcquireSemaphores[i], nullptr);
			vkDestroySemaphore(gpuCtx->vkDevice, gpuCtx->vkRenderCompleteSemaphores[i], nullptr);
		}

		vkDestroyFence(gpuCtx->vkDevice, gpuCtx->vkImmediateFence, nullptr);

		vkDestroyCommandPool(gpuCtx->vkDevice, gpuCtx->vkCommandPool, nullptr);

		DestroySwapchain();

		vkDestroySurfaceKHR(gpuCtx->vkInstance, gpuCtx->vkSurface, nullptr);

		vmaDestroyAllocator(gpuCtx->vmaAllocator);

		vkDestroyDevice(gpuCtx->vkDevice, nullptr);

#if WITH_DEBUG_RENDERING_FEATURES
		vkDestroyDebugUtilsMessengerEXT(gpuCtx->vkInstance, gpuCtx->vkDebugUtilsMessenger, nullptr);
#endif // WITH_DEBUG_RENDERING_FEATURES

		vkDestroyInstance(gpuCtx->vkInstance, nullptr);
	}

	CommandBuffer* GPUDevice::GetCommandBuffer() { return &gpuCtx->frameCommandBuffers[gpuCtx->frameInFlightIdx]; }
	THandle<Texture> GPUDevice::GetPresentTexture() { return gpuCtx->swapchainImages[gpuCtx->swapChainImageIdx]; }

	void GPUDevice::WaitGPUIdle() { vkCheck(vkDeviceWaitIdle(gpuCtx->vkDevice)); }

	bool GPUDevice::BeginRenderFrame()
	{
		/* Wait for gpu fence */
		vkCheck(vkWaitForFences(
			gpuCtx->vkDevice, 1, &gpuCtx->vkFrameFences[gpuCtx->frameInFlightIdx], VK_TRUE, Renderer::gpuTimeOut
		));

		FlushDestroyQueue(gpuCtx->frameInFlightIdx);

		/* Acquire swapchain image */
		const VkResult acquireNextImageResult = vkAcquireNextImageKHR(
			gpuCtx->vkDevice,
			gpuCtx->vkSwapchain,
			Renderer::gpuTimeOut,
			gpuCtx->vkImageAcquireSemaphores[gpuCtx->frameInFlightIdx],
			VK_NULL_HANDLE,
			&gpuCtx->swapChainImageIdx
		);

		if (acquireNextImageResult == VK_ERROR_OUT_OF_DATE_KHR || acquireNextImageResult == VK_SUBOPTIMAL_KHR)
		{
			/* Acquire failed */
			RequestSwapchainResize();
			return false;
		}
		else
		{
			/* Acquire succeeded (probably) */
			vkCheck(acquireNextImageResult);

			/* Reset fence */
			vkCheck(vkResetFences(gpuCtx->vkDevice, 1, &gpuCtx->vkFrameFences[gpuCtx->frameInFlightIdx]));
			CommandBuffer currentCommandBuffer = gpuCtx->frameCommandBuffers[gpuCtx->frameInFlightIdx];
			BeginCommandBuffer(currentCommandBuffer);

			/* NOTE(SS): Serialize frame-to-frame work. We don't want to make multiple frames overlap.
							 https://erfan-ahmadi.github.io/blog/frames-in-flight/ */
			{
				const VkMemoryBarrier2 memoryBarrier = {
					.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
					.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
					.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
					.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
					.dstAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
				};

				const VkDependencyInfo dependencyInfo = {
					.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
					.memoryBarrierCount = 1,
					.pMemoryBarriers = &memoryBarrier,
				};

				CommandBufferContext* cmdContext = GetCmdCtx(currentCommandBuffer.context);
				vkCmdPipelineBarrier2(cmdContext->vkCmd, &dependencyInfo);
			}

			return true;
		}
	}

	void GPUDevice::EndRenderFrame()
	{
		EndCommandBuffer(gpuCtx->frameCommandBuffers[gpuCtx->frameInFlightIdx]);

		/* Submit frame's command buffer */
		const VkSemaphoreSubmitInfo waitSemaphoreInfo = {
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = gpuCtx->vkImageAcquireSemaphores[gpuCtx->frameInFlightIdx],
			.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, // We are bitting at the end of the frame
		};

		CommandBufferContext* cmdContext = GetCmdCtx(gpuCtx->frameCommandBuffers[gpuCtx->frameInFlightIdx].context);
		const VkCommandBufferSubmitInfo cmdSubmitInfo = {
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
			.commandBuffer = cmdContext->vkCmd,
		};

		const VkSemaphoreSubmitInfo signalSemaphoreInfo = {
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = gpuCtx->vkRenderCompleteSemaphores[gpuCtx->swapChainImageIdx],
			.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, // We are bitting at the end of the frame
		};

		const VkSubmitInfo2 submitInfo = {
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
			.waitSemaphoreInfoCount = 1,
			.pWaitSemaphoreInfos = &waitSemaphoreInfo,
			.commandBufferInfoCount = 1,
			.pCommandBufferInfos = &cmdSubmitInfo,
			.signalSemaphoreInfoCount = 1,
			.pSignalSemaphoreInfos = &signalSemaphoreInfo,
		};
		vkCheck(vkQueueSubmit2(gpuCtx->vkGraphicsQueue, 1, &submitInfo, gpuCtx->vkFrameFences[gpuCtx->frameInFlightIdx]));

		/* Present Image */
		const VkPresentInfoKHR presentInfo = {
			.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &gpuCtx->vkRenderCompleteSemaphores[gpuCtx->swapChainImageIdx],
			.swapchainCount = 1,
			.pSwapchains = &gpuCtx->vkSwapchain,
			.pImageIndices = &gpuCtx->swapChainImageIdx,
		};

		const VkResult queuePresentResult = vkQueuePresentKHR(gpuCtx->vkGraphicsQueue, &presentInfo);
		if (queuePresentResult == VK_ERROR_OUT_OF_DATE_KHR || queuePresentResult == VK_SUBOPTIMAL_KHR)
		{
			RequestSwapchainResize();
		}
		else
		{
			vkCheck(queuePresentResult);
		}

		/* Bump frame idx */
		++gpuCtx->frameIdx;
		gpuCtx->frameInFlightIdx = gpuCtx->frameIdx % Renderer::maxFramesInFlight;
	}

	void GPUDevice::FlushDestroyQueue(u32 frameInFlightIndex)
	{
		DestroyQueue& queue = gpuCtx->perFrameDestroyQueues[frameInFlightIndex];

		for (THandle<Texture> handle : queue.texturesToDestroy)
		{
			IntTexture* texture = gpuCtx->texturePool.GetInternal(handle);
			check(texture);
			vkDestroyImageView(gpuCtx->vkDevice, texture->vkImageView, nullptr);
			vmaDestroyImage(gpuCtx->vmaAllocator, texture->vkImage, texture->vmaAllocation);

			gpuCtx->texturePool.Release(handle);
		}
		queue.texturesToDestroy.Clear();

		for (THandle<Sampler> handle : queue.samplerToDestroy)
		{
			IntSampler* sampler = gpuCtx->samplerPool.GetInternal(handle);
			check(sampler);
			vkDestroySampler(gpuCtx->vkDevice, sampler->vkSampler, nullptr);

			gpuCtx->samplerPool.Release(handle);
		}
		queue.samplerToDestroy.Clear();

		for (THandle<Buffer> handle : queue.buffersToDestroy)
		{
			IntBuffer* buffer = gpuCtx->bufferPool.GetInternal(handle);
			check(buffer);
			vmaDestroyBuffer(gpuCtx->vmaAllocator, buffer->vkBuffer, buffer->vmaAllocation);

			gpuCtx->bufferPool.Release(handle);
		}
		queue.buffersToDestroy.Clear();

		for (THandle<Pipeline> handle : queue.pipelinesToDestroy)
		{
			IntPipeline* pipeline = gpuCtx->pipelinePool.GetInternal(handle);
			check(pipeline);

			vkDestroyPipeline(gpuCtx->vkDevice, pipeline->vkPipeline, nullptr);

			gpuCtx->pipelinePool.Release(handle);
		}
		queue.pipelinesToDestroy.Clear();
	}

	u64 GPUDevice::GetFrameIdx() { return gpuCtx->frameIdx; }

	void GPUDevice::CreateSwapchain(UVec2 framebufferSize)
	{
		VkSurfaceCapabilitiesKHR vkSurfaceCapabilities;
		vkCheck(
			vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpuCtx->vkPhysicalDevice, gpuCtx->vkSurface, &vkSurfaceCapabilities)
		);

		/* Handle Wayland shenanigans */
		VkExtent2D swapchainExtent = vkSurfaceCapabilities.currentExtent;
		if (swapchainExtent.width == U32_MAX)
		{
			swapchainExtent = ToVkExtent2D(framebufferSize);
		}

		// TODO(SS): Replace with proper present mode and swapchain format handling
		const VkFormat swapchainFormat = VK_FORMAT_B8G8R8A8_SRGB;
		const VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;

		const VkSwapchainCreateInfoKHR swapchainCI
			= {.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
				.surface = gpuCtx->vkSurface,
				.minImageCount = vkSurfaceCapabilities.minImageCount,
				.imageFormat = swapchainFormat,
				.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
				.imageExtent = swapchainExtent,
				.imageArrayLayers = 1,
				.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
				.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
				.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
				.presentMode = presentMode};
		vkCheck(vkCreateSwapchainKHR(gpuCtx->vkDevice, &swapchainCI, nullptr, &gpuCtx->vkSwapchain));

		/* Obtain swapchain images */
		u32 imagesCount = Renderer::maxFramesInFlight;
		VkImage swapchainImages[Renderer::maxFramesInFlight];
		vkCheck(vkGetSwapchainImagesKHR(gpuCtx->vkDevice, gpuCtx->vkSwapchain, &imagesCount, swapchainImages));

		for (u32 i = 0; i < imagesCount; ++i)
		{
			/* Create abstraction */
			const THandle<Texture> textureHandle = gpuCtx->texturePool.Acquire();
			check(textureHandle);

			gpuCtx->swapchainImages.Push(textureHandle);

			Texture* texture = gpuCtx->texturePool.Get(textureHandle);
			*texture = {
				.flags = ETexFlags::SwapChain,
				.format = EPixFormat::BGRA8_srgb,
				.width = IntCast<u16>(swapchainExtent.width),
				.height = IntCast<u16>(swapchainExtent.height),
				.name = Name("SwapchainImage"),
			};

			IntTexture* intTexture = gpuCtx->texturePool.GetInternal(textureHandle);
			*intTexture = {
				.vkImage = swapchainImages[i],
			};

			/* CreateImageView */
			const VkImageViewCreateInfo imageViewCI
				= {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.image = intTexture->vkImage,
					.viewType = VK_IMAGE_VIEW_TYPE_2D,
					.format = swapchainFormat,
					.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1}};
			vkCheck(vkCreateImageView(gpuCtx->vkDevice, &imageViewCI, nullptr, &intTexture->vkImageView));

			SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_IMAGE_VIEW, intTexture->vkImageView, "SwapChainImage_View");
			SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_IMAGE, intTexture->vkImage, "SwapChainImage");
		}

		TURBO_LOG(
			Log, "Swapchain created. [%ux%u] (Frames: %u)", swapchainExtent.width, swapchainExtent.height, imagesCount
		);
	}

	void GPUDevice::DestroySwapchain()
	{
		if (gpuCtx->vkSwapchain)
		{
			vkDestroySwapchainKHR(gpuCtx->vkDevice, gpuCtx->vkSwapchain, nullptr);
			gpuCtx->vkSwapchain = nullptr;
		}

		for (THandle<Texture> handle : gpuCtx->swapchainImages)
		{
			IntTexture* intTexture = gpuCtx->texturePool.GetInternal(handle);
			vkDestroyImageView(gpuCtx->vkDevice, intTexture->vkImageView, nullptr);

			gpuCtx->texturePool.Release(handle);
		}
		gpuCtx->swapchainImages.Clear();
	}

	void GPUDevice::RecreateSwapChain(UVec2 frameBufferSize)
	{
		WaitGPUIdle();

		gpuCtx->bSwapchainRecreateRequested = false;

		DestroySwapchain();
		CreateSwapchain(frameBufferSize);
	}

	void GPUDevice::RequestSwapchainResize() { gpuCtx->bSwapchainRecreateRequested = true; }
	bool GPUDevice::ShouldRecreateSwapchain() { return gpuCtx->bSwapchainRecreateRequested; }

	UVec2 GPUDevice::GetSurfaceSize()
	{
		check(gpuCtx->swapchainImages.size > 0);
		Texture* texture = Access(gpuCtx->swapchainImages.First());

		return {texture->width, texture->height};
	}

	CommandBuffer* GPUDevice::BeginImmediateSubmit()
	{
		BeginCommandBuffer(gpuCtx->immediateCommandBuffer);
		return &gpuCtx->immediateCommandBuffer;
	}

	void GPUDevice::EndImmediateSubmit()
	{
		EndCommandBuffer(gpuCtx->immediateCommandBuffer);

		CommandBufferContext* cmdContext = GetCmdCtx(gpuCtx->immediateCommandBuffer.context);
		const VkCommandBufferSubmitInfo cmdSubmitInfo = {
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
			.commandBuffer = cmdContext->vkCmd,
		};

		const VkSubmitInfo2 submitInfo = {
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
			.commandBufferInfoCount = 1,
			.pCommandBufferInfos = &cmdSubmitInfo,
		};
		vkCheck(vkQueueSubmit2(gpuCtx->vkGraphicsQueue, 1, &submitInfo, gpuCtx->vkImmediateFence));
		vkCheck(vkWaitForFences(gpuCtx->vkDevice, 1, &gpuCtx->vkImmediateFence, VK_TRUE, Renderer::gpuTimeOut));
		vkCheck(vkResetFences(gpuCtx->vkDevice, 1, &gpuCtx->vkImmediateFence));
	}

	static void ImGuiCheckVkResultFN(VkResult result) { vkCheck(result); }

	void GPUDevice::ImGuiInit(Engine* engine)
	{
		const Texture* texture = Access(gpuCtx->swapchainImages.First());
		const VkFormat swapchainImageFormat = ToVkFormat(texture->format);

		VkShaderModuleCreateInfo* vertexShader = LoadShader(engine->persistentMemory, "ImGui/ImGui.vert");
		VkShaderModuleCreateInfo* fragmentShader = LoadShader(engine->persistentMemory, "ImGui/ImGui.frag");

		ImGui_ImplVulkan_InitInfo initInfo = {
			.Instance = gpuCtx->vkInstance,
			.PhysicalDevice = gpuCtx->vkPhysicalDevice,
			.Device = gpuCtx->vkDevice,
			.QueueFamily = gpuCtx->graphicsQueueFamily,
			.Queue = gpuCtx->vkGraphicsQueue,
			.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE,
			.MinImageCount = Renderer::maxFramesInFlight,
			.ImageCount = Renderer::maxFramesInFlight,
			.PipelineInfoMain = {
				.PipelineRenderingCreateInfo = {
					.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
					.colorAttachmentCount = 1,
					.pColorAttachmentFormats = &swapchainImageFormat,
				},
			},
			.UseDynamicRendering = true,
			.CheckVkResultFn = ImGuiCheckVkResultFN,
			.CustomShaderVertCreateInfo = *vertexShader,
			.CustomShaderFragCreateInfo = *fragmentShader,
		};
		engine->platform->ImGuiPlatformInitForVulkan();
		ImGui_ImplVulkan_Init(&initInfo);
	}

	void GPUDevice::ImGuiNewFrame() { ImGui_ImplVulkan_NewFrame(); }

	void GPUDevice::ImGuiShutdown() { ImGui_ImplVulkan_Shutdown(); }

	THandle<Texture> GPUDevice::CreateTexture(const TextureDesc builder)
	{
		THandle<Texture> handle = gpuCtx->texturePool.Acquire();
		Texture* texture = gpuCtx->texturePool.Get(handle);
		IntTexture* intTexture = gpuCtx->texturePool.GetInternal(handle);
		check(texture && intTexture);

		*texture = {
			.flags = builder.flags,
			.format = builder.format,
			.width = builder.width,
			.height = builder.height,
			.depth = builder.depth,
			.numMips = builder.numMips,
			.name = builder.name,
		};
		*intTexture = {};

		/* Create Image */
		VkImageUsageFlags imageFlags = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		imageFlags |= (builder.flags & ETexFlags::SampledImage) != 0 ? VK_IMAGE_USAGE_SAMPLED_BIT : 0;
		imageFlags |= (builder.flags & ETexFlags::StorageImage) != 0 ? VK_IMAGE_USAGE_STORAGE_BIT : 0;

		if ((builder.flags & ETexFlags::RenderTarget) != 0)
		{
			imageFlags |= HasDepthOrStencil(builder.format) ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
																			: VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		}

		VkImageCreateInfo imageCI = {
			.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
			.imageType = ToVkImageType(builder.type),
			.format = ToVkFormat(builder.format),
			.extent = {
				.width = builder.width,
				.height = builder.height,
				.depth = builder.depth,
			},
			.mipLevels = builder.numMips,
			.arrayLayers = 1,
			.samples = VK_SAMPLE_COUNT_1_BIT,
			.tiling = VK_IMAGE_TILING_OPTIMAL,
			.usage = imageFlags,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
			.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
		};

		VmaAllocationCreateInfo allocationCI = {
			.usage = VMA_MEMORY_USAGE_AUTO,
		};

		VmaAllocationInfo allocationInfo = {};
		vkCheck(vmaCreateImage(
			gpuCtx->vmaAllocator,
			&imageCI,
			&allocationCI,
			&intTexture->vkImage,
			&intTexture->vmaAllocation,
			&allocationInfo
		));
		SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_IMAGE, intTexture->vkImage, texture->name.stringLookUp);

		/* CreateImageView */
		const VkImageViewCreateInfo imageViewCI
			= {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.image = intTexture->vkImage,
				.viewType = ToVkImageViewType(builder.type),
				.format = ToVkFormat(builder.format),
				.subresourceRange
				= {.aspectMask = HasDepthOrStencil(builder.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT,
					.levelCount = builder.numMips,
					.layerCount = 1}};
		vkCheck(vkCreateImageView(gpuCtx->vkDevice, &imageViewCI, nullptr, &intTexture->vkImageView));
		SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_IMAGE_VIEW, intTexture->vkImageView, texture->name.stringLookUp);

		/* Bind to bindless */
		{
			u8* descriptorBufferStart = GetDescriptorBufferAddr(gpuCtx);

			/* Sampled image */
			if ((builder.flags & ETexFlags::SampledImage) != 0)
			{
				VkDescriptorImageInfo imageInfo
					= {.imageView = intTexture->vkImageView, .imageLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL};

				VkDescriptorGetInfoEXT descriptorGetInfo
					= {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_GET_INFO_EXT,
						.type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
						.data = {.pSampledImage = &imageInfo}};

				u8* sampledImageArrayAddr = descriptorBufferStart + gpuCtx->bindingOffsets[BindingIdx_SampledImage];
				u8* sampledImageAddr
					= sampledImageArrayAddr + handle.GetIndex() * gpuCtx->descriptorSizes[BindingIdx_SampledImage];

				vkGetDescriptorEXT(
					gpuCtx->vkDevice, &descriptorGetInfo, gpuCtx->descriptorSizes[BindingIdx_SampledImage], sampledImageAddr
				);
			}

			/* Storage image */
			if ((builder.flags & ETexFlags::StorageImage) != 0)
			{
				VkDescriptorImageInfo imageInfo
					= {.imageView = intTexture->vkImageView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL};

				VkDescriptorGetInfoEXT descriptorGetInfo
					= {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_GET_INFO_EXT,
						.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
						.data = {.pStorageImage = &imageInfo}};

				u8* storageImageArrayAddr = descriptorBufferStart + gpuCtx->bindingOffsets[BindingIdx_StorageImage];
				u8* storageImageAddr
					= storageImageArrayAddr + handle.GetIndex() * gpuCtx->descriptorSizes[BindingIdx_StorageImage];

				vkGetDescriptorEXT(
					gpuCtx->vkDevice, &descriptorGetInfo, gpuCtx->descriptorSizes[BindingIdx_StorageImage], storageImageAddr
				);
			}
		}

		return handle;
	}

	THandle<Sampler> GPUDevice::CreateSampler(const SamplerDesc builder)
	{
		THandle<Sampler> handle = gpuCtx->samplerPool.Acquire();
		Sampler* sampler = gpuCtx->samplerPool.Get(handle);
		IntSampler* intSampler = gpuCtx->samplerPool.GetInternal(handle);
		check(intSampler);

		*sampler = {.name = builder.name};

		const VkSamplerCreateInfo samplerCI
			= {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
				.magFilter = ToVkFilter(builder.magFilter),
				.minFilter = ToVkFilter(builder.minFilter),
				.mipmapMode = ToVkSamplerMipmapMode(builder.mipFilter),
				.addressModeU = ToVkSamplerAddressMode(builder.addressMode),
				.addressModeV = ToVkSamplerAddressMode(builder.addressMode),
				.addressModeW = ToVkSamplerAddressMode(builder.addressMode),
				.minLod = 0,
				.maxLod = VK_LOD_CLAMP_NONE};
		vkCreateSampler(gpuCtx->vkDevice, &samplerCI, nullptr, &intSampler->vkSampler);

		/* Bind to bindless */
		{
			const VkDescriptorGetInfoEXT descriptorGetInfo
				= {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_GET_INFO_EXT,
					.type = VK_DESCRIPTOR_TYPE_SAMPLER,
					.data = {.pSampler = &intSampler->vkSampler}};

			u8* descriptorBufferStart = GetDescriptorBufferAddr(gpuCtx);
			u8* samplerArrayAddr = descriptorBufferStart + gpuCtx->bindingOffsets[BindingIdx_Sampler];
			u8* samplerAddr = samplerArrayAddr + handle.GetIndex() * gpuCtx->descriptorSizes[BindingIdx_Sampler];

			vkGetDescriptorEXT(
				gpuCtx->vkDevice, &descriptorGetInfo, gpuCtx->descriptorSizes[BindingIdx_Sampler], samplerAddr
			);
		}

		return handle;
	}

	THandle<Buffer> GPUDevice::CreateBuffer(const BufferDesc builder)
	{
		THandle<Buffer> handle = gpuCtx->bufferPool.Acquire();
		Buffer* buffer = gpuCtx->bufferPool.Get(handle);
		IntBuffer* intBuffer = gpuCtx->bufferPool.GetInternal(handle);
		check(buffer && intBuffer);

		*buffer = {
			.flags = builder.flags,
			.size = builder.size,
			.name = builder.name,
		};
		*intBuffer = {};

		VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
										 | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		usage |= (builder.flags & EBufFlags::UniformBuffer) != 0 ? VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT : 0;
		usage |= (builder.flags & EBufFlags::StorageBuffer) != 0 ? VK_BUFFER_USAGE_STORAGE_BUFFER_BIT : 0;
		usage |= (builder.flags & EBufFlags::IndexBuffer) != 0 ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : 0;
		usage |= (builder.flags & EBufFlags::IndirectBuffer) != 0 ? VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT : 0;
		constexpr VkBufferUsageFlags DescriptorBufferFlags
			= VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT | VK_BUFFER_USAGE_SAMPLER_DESCRIPTOR_BUFFER_BIT_EXT;
		usage |= (builder.flags & EBufFlags::DescriptorBuffer) != 0 ? DescriptorBufferFlags : 0;

		VkBufferCreateInfo bufferCI = {
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = builder.size,
			.usage = usage,
		};

		VmaAllocationCreateInfo allocationCI = {
			.usage = VMA_MEMORY_USAGE_AUTO,
			.minAlignment = builder.minAlignment,
		};
		allocationCI.flags
			|= (builder.flags & EBufFlags::CreateMapped) != 0
				 ? (VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT)
				 : 0;

		VmaAllocationInfo allocationInfo = {};
		vkCheck(vmaCreateBuffer(
			gpuCtx->vmaAllocator,
			&bufferCI,
			&allocationCI,
			&intBuffer->vkBuffer,
			&intBuffer->vmaAllocation,
			&allocationInfo
		));
		SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_BUFFER, intBuffer->vkBuffer, builder.name.stringLookUp);

		buffer->mappedAddress = allocationInfo.pMappedData;

		const VkBufferDeviceAddressInfo deviceAddressInfo = {
			.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
			.buffer = intBuffer->vkBuffer,
		};
		buffer->bindlessIndex = vkGetBufferDeviceAddress(gpuCtx->vkDevice, &deviceAddressInfo);

		return handle;
	}

	THandle<Pipeline> GPUDevice::CreateComputePipeline(const ComputePipelineDesc builder)
	{
		THandle<Pipeline> handle = gpuCtx->pipelinePool.Acquire();
		Pipeline* pipeline = gpuCtx->pipelinePool.Get(handle);
		*pipeline = {
			.bindPoint = EBindPoint::Compute,
			.name = builder.name,
		};
		IntPipeline* intPipeline = gpuCtx->pipelinePool.GetInternal(handle);
		*intPipeline = {};

		gpuCtx->ShaderCompilerArena.Clear();
		VkShaderModuleCreateInfo* loadedShader = LoadShader(gpuCtx->ShaderCompilerArena, builder.shaderPath);

		const VkPipelineShaderStageCreateInfo stageInfo
			= {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.pNext = loadedShader,
				.stage = VK_SHADER_STAGE_COMPUTE_BIT,
				.pName = "main"};

		const VkComputePipelineCreateInfo pipelineCI = {
			.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
			.flags = VK_PIPELINE_CREATE_DESCRIPTOR_BUFFER_BIT_EXT,
			.stage = stageInfo,
			.layout = gpuCtx->vkBindlessPipelineLayout,
		};

		vkCheck(vkCreateComputePipelines(gpuCtx->vkDevice, nullptr, 1, &pipelineCI, nullptr, &intPipeline->vkPipeline));
		SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_PIPELINE, intPipeline->vkPipeline, builder.name.stringLookUp);

		TURBO_LOG(Log, "Creating Compute Pipeline: %s", builder.name.stringLookUp);

		return handle;
	}

	THandle<Pipeline> GPUDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc builder)
	{
		check(builder.numColorAttachments > 0 && builder.numColorAttachments <= Renderer::maxColorAttachments);
		check(builder.numShaderStages > 0 && builder.numShaderStages <= (u8)EShaderStage::NumGraphics);

		THandle<Pipeline> handle = gpuCtx->pipelinePool.Acquire();
		Pipeline* pipeline = gpuCtx->pipelinePool.Get(handle);
		*pipeline = {
			.bindPoint = EBindPoint::Graphics,
			.name = builder.name,
		};
		IntPipeline* intPipeline = gpuCtx->pipelinePool.GetInternal(handle);
		*intPipeline = {};

		/* Load shaders and create shader stages create infos */
		gpuCtx->ShaderCompilerArena.Clear();
		VkPipelineShaderStageCreateInfo shaderStageCIs[(u8)EShaderStage::NumGraphics];

		for (u32 stageId = 0; stageId < builder.numShaderStages; ++stageId)
		{
			const ShaderStage& shaderStage = builder.shaderStates[stageId];

			VkShaderModuleCreateInfo* loadedShader = LoadShader(gpuCtx->ShaderCompilerArena, shaderStage.shaderPath);

			VkPipelineShaderStageCreateInfo& stageCI = shaderStageCIs[stageId];
			stageCI = VkPipelineShaderStageCreateInfo{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.pNext = loadedShader,
				.stage = ToVkShaderStageFlags(shaderStage.stage),
				.pName = shaderStage.shaderEntryPoint.stringLookUp
			};
		}

		VkGraphicsPipelineCreateInfo pipelineCI
			= {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
				.flags = VK_PIPELINE_CREATE_DESCRIPTOR_BUFFER_BIT_EXT,
				.stageCount = builder.numShaderStages,
				.pStages = shaderStageCIs,
				.layout = gpuCtx->vkBindlessPipelineLayout};

		const VkPipelineVertexInputStateCreateInfo vertexInputStateCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		};
		pipelineCI.pVertexInputState = &vertexInputStateCI;

		const VkPipelineInputAssemblyStateCreateInfo inputAssemblyState = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
			.topology = ToVkPrimitiveTopology(builder.topology),
		};
		pipelineCI.pInputAssemblyState = &inputAssemblyState;

		/* Color blending */
		VkPipelineColorBlendAttachmentState vkBlendStates[Renderer::maxColorAttachments];
		for (u32 i = 0; i < builder.numColorAttachments; ++i)
		{
			const BlendState& blendState = builder.blendStates[i];

			vkBlendStates[i] = {
				.blendEnable = ToVkBool(blendState.bBlendEnabled),
				.srcColorBlendFactor = ToVkBlendFactor(blendState.srcColorFactor),
				.dstColorBlendFactor = ToVkBlendFactor(blendState.dstColorFactor),
				.colorBlendOp = ToVkBlendOp(blendState.colorOp),
				.srcAlphaBlendFactor = ToVkBlendFactor(blendState.srcAlphaFactor),
				.dstAlphaBlendFactor = ToVkBlendFactor(blendState.dstAlphaFactor),
				.alphaBlendOp = ToVkBlendOp(blendState.alphaOp),
				.colorWriteMask = ToVkColorWriteMask(blendState.componentMask),
			};
		}

		const VkPipelineColorBlendStateCreateInfo colorBlending
			= {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
				.attachmentCount = builder.numColorAttachments,
				.pAttachments = vkBlendStates};
		pipelineCI.pColorBlendState = &colorBlending;

		const VkPipelineDepthStencilStateCreateInfo depthStencilCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
			.depthTestEnable = ToVkBool((builder.depthStencilFlags & EDepthStencilFlags::EnableDepthTest) != 0),
			.depthWriteEnable = ToVkBool((builder.depthStencilFlags & EDepthStencilFlags::EnableWriteDepth) != 0),
			.depthCompareOp = ToVkCompareOp(builder.depthCompareOp),
			// .stencilTestEnable = ToVkBool((builder.depthStencilFlags & EDepthStencilFlags::EnableStencil) != 0),
			.minDepthBounds = 0.f,
			.maxDepthBounds = 1.f,
		};
		pipelineCI.pDepthStencilState = &depthStencilCI;

		const VkPipelineMultisampleStateCreateInfo multisampleStateCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
			.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
			.sampleShadingEnable = VK_FALSE,
		};
		pipelineCI.pMultisampleState = &multisampleStateCI;

		const VkPipelineRasterizationStateCreateInfo rasterizationStateCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
			.polygonMode = ToVkPolygonMode(builder.polygonMode),
			.cullMode = ToVkCullModeFlags(builder.cullMode),
			.frontFace = ToVkFrontFace(builder.frontFace),
			.lineWidth = 1.f,
		};
		pipelineCI.pRasterizationState = &rasterizationStateCI;

		const VkPipelineViewportStateCreateInfo viewportStateCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
			.viewportCount = 1,
			.scissorCount = 1,
		};
		pipelineCI.pViewportState = &viewportStateCI;

		const VkDynamicState dynamicStates[] = {
			VK_DYNAMIC_STATE_VIEWPORT,
			VK_DYNAMIC_STATE_SCISSOR,
		};

		const VkPipelineDynamicStateCreateInfo dynamicStateCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
			.dynamicStateCount = arrayLen(dynamicStates),
			.pDynamicStates = dynamicStates,
		};
		pipelineCI.pDynamicState = &dynamicStateCI;

		VkFormat colorAttachmentFormats[Renderer::maxColorAttachments];
		for (u32 i = 0; i < builder.numColorAttachments; ++i)
		{
			colorAttachmentFormats[i] = ToVkFormat(builder.colorAttachmentFormats[i]);
		}

		const VkPipelineRenderingCreateInfo pipelineRenderingCI = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
			.colorAttachmentCount = builder.numColorAttachments,
			.pColorAttachmentFormats = colorAttachmentFormats,
			.depthAttachmentFormat = ToVkFormat(builder.depthStencilFormat),
			.stencilAttachmentFormat = VK_FORMAT_UNDEFINED,
		};
		pipelineCI.pNext = &pipelineRenderingCI;

		vkCheck(vkCreateGraphicsPipelines(gpuCtx->vkDevice, nullptr, 1, &pipelineCI, nullptr, &intPipeline->vkPipeline));
		SetResourceName(gpuCtx->vkDevice, VK_OBJECT_TYPE_PIPELINE, intPipeline->vkPipeline, builder.name.stringLookUp);

		return handle;
	}

	Texture* GPUDevice::Access(THandle<Texture> handle) { return gpuCtx->texturePool.Get(handle); }
	Sampler* GPUDevice::Access(THandle<Sampler> handle) { return gpuCtx->samplerPool.Get(handle); }
	Buffer* GPUDevice::Access(THandle<Buffer> handle) { return gpuCtx->bufferPool.Get(handle); }
	Pipeline* GPUDevice::Access(THandle<Pipeline> handle) { return gpuCtx->pipelinePool.Get(handle); }

	void GPUDevice::Destroy(THandle<Texture> handle)
	{
		check(gpuCtx->texturePool.Get(handle));
		GetCurrentFrameDestroyQueue(gpuCtx).texturesToDestroy.Push(handle);
	}

	void GPUDevice::Destroy(THandle<Sampler> handle)
	{
		check(gpuCtx->samplerPool.Get(handle));
		GetCurrentFrameDestroyQueue(gpuCtx).samplerToDestroy.Push(handle);
	}

	void GPUDevice::Destroy(THandle<Buffer> handle)
	{
		check(gpuCtx->bufferPool.Get(handle));
		GetCurrentFrameDestroyQueue(gpuCtx).buffersToDestroy.Push(handle);
	}

	void GPUDevice::Destroy(THandle<Pipeline> handle)
	{
		check(gpuCtx->pipelinePool.Get(handle));
		GetCurrentFrameDestroyQueue(gpuCtx).pipelinesToDestroy.Push(handle);
	}

	// ##################################################################################
	//                                Command buffer
	// ##################################################################################

	void CommandBuffer::BufferBarrier(THandle<Buffer> handle, EBufState oldUsage, EBufState newUsage)
	{
		VkPipelineStageFlags2 srcStageMask = {};
		VkAccessFlags2 srcAccessMask = {};
		VkPipelineStageFlags2 dstStageMask = {};
		VkAccessFlags2 dstAccessMask = {};

		FindStageAccess(oldUsage, srcStageMask, srcAccessMask);
		FindStageAccess(newUsage, dstStageMask, dstAccessMask);

		const VkMemoryBarrier2 memoryBarrier = {
			.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
			.srcStageMask = srcStageMask,
			.srcAccessMask = srcAccessMask,
			.dstStageMask = dstStageMask,
			.dstAccessMask = dstAccessMask,
		};

		const VkDependencyInfo dependencyInfo = {
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.memoryBarrierCount = 1,
			.pMemoryBarriers = &memoryBarrier,
		};

		vkCmdPipelineBarrier2(cmdCtx->vkCmd, &dependencyInfo);
	}

	void CommandBuffer::TextureBarrier(THandle<Texture> handle, ETexState oldState, ETexState newState)
	{
		VkPipelineStageFlags2 srcStageMask = {};
		VkAccessFlags2 srcAccessMask = {};
		VkPipelineStageFlags2 dstStageMask = {};
		VkAccessFlags2 dstAccessMask = {};

		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);
		const Texture* texture = gpuContext->texturePool.Get(handle);
		const IntTexture* intTexture = gpuContext->texturePool.GetInternal(handle);

		FindStageAccess(oldState, texture->format, srcStageMask, srcAccessMask);
		FindStageAccess(newState, texture->format, dstStageMask, dstAccessMask);
		VkImageLayout srcLayout = FindLayout(oldState, texture->format);
		VkImageLayout dstLayout = FindLayout(newState, texture->format);

		const bool bDepthStencil = HasDepthOrStencil(texture->format);
		VkImageAspectFlags imageAspect = VK_IMAGE_ASPECT_COLOR_BIT;

		if (bDepthStencil)
		{
			imageAspect = 0;
			imageAspect |= HasDepth(texture->format) ? VK_IMAGE_ASPECT_DEPTH_BIT : 0;
			imageAspect |= HasStencil(texture->format) ? VK_IMAGE_ASPECT_STENCIL_BIT : 0;
		}

		const VkImageMemoryBarrier2 imageBarrier = {
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = srcStageMask,
			.srcAccessMask = srcAccessMask,
			.dstStageMask = dstStageMask,
			.dstAccessMask = dstAccessMask,
			.oldLayout = srcLayout,
			.newLayout = dstLayout,
			.image = intTexture->vkImage,
			.subresourceRange = {.aspectMask = imageAspect, .levelCount = texture->numMips, .layerCount = 1},
		};

		const VkDependencyInfo dependencyInfo = {
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &imageBarrier,
		};

		vkCmdPipelineBarrier2(cmdCtx->vkCmd, &dependencyInfo);
	}

	void CommandBuffer::BindPipeline(THandle<Pipeline> handle)
	{
		DeviceContext* gpuContext = GetGpuCtx(gpu->context);

		Pipeline* pipeline = gpuContext->pipelinePool.Get(handle);
		IntPipeline* intPipeline = gpuContext->pipelinePool.GetInternal(handle);

		vkCmdBindPipeline(cmdCtx->vkCmd, ToVkPipelineBindPoint(pipeline->bindPoint), intPipeline->vkPipeline);
		boundPipeline = handle;
	}

	void CommandBuffer::PushConstants(ByteView data)
	{
		check(boundPipeline);
		DeviceContext* gpuContext = GetGpuCtx(gpu->context);

		vkCmdPushConstants(
			cmdCtx->vkCmd, gpuContext->vkBindlessPipelineLayout, VK_SHADER_STAGE_ALL, 0, data.size, data.data
		);
	}

	void CommandBuffer::BeginRendering(const BeginRenderingInfo& info)
	{
		DeviceContext* gpuContext = GetGpuCtx(gpu->context);

		VkRenderingInfo renderingInfo = {
			.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
			.layerCount = 1,
			.colorAttachmentCount = info.numColorAttachments,
		};

		check(info.numColorAttachments <= Renderer::maxColorAttachments);

		/* Init render area from attachment size */
		if (info.numColorAttachments > 0)
		{
			Texture* texture = gpu->Access(info.colorAttachments[0].texture);
			renderingInfo.renderArea = {.extent = ToVkExtent2D(texture->Size2D())};
		}
		else
		{
			check(info.depthAttachment.texture);
			Texture* texture = gpu->Access(info.depthAttachment.texture);
			renderingInfo.renderArea = {.extent = ToVkExtent2D(texture->Size2D())};
		}

		/* Color attachments */
		VkRenderingAttachmentInfo colorAttachmentInfos[Renderer::maxColorAttachments];
		for (u32 i = 0; i < info.numColorAttachments; ++i)
		{
			const ColorAttachmentInfo& attachmentInfo = info.colorAttachments[i];
			IntTexture* intAttachment = gpuContext->texturePool.GetInternal(attachmentInfo.texture);

			colorAttachmentInfos[i] = {
				.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
				.imageView = intAttachment->vkImageView,
				.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
				.loadOp = ToVkAttachmentLoadOp(attachmentInfo.loadOp),
				.storeOp = ToVkAttachmentStoreOp(attachmentInfo.storeOp),
				.clearValue = {
					.color = {
						.float32 = {
							attachmentInfo.clearValue.vec.x,
							attachmentInfo.clearValue.vec.y,
							attachmentInfo.clearValue.vec.z,
							attachmentInfo.clearValue.vec.w,
						},
					},
				},
			};
		}
		renderingInfo.pColorAttachments = colorAttachmentInfos;

		/* depth attachment */
		VkRenderingAttachmentInfo depthAttachmentInfo;
		if (info.depthAttachment.texture)
		{
			IntTexture* intAttachment = gpuContext->texturePool.GetInternal(info.depthAttachment.texture);

			depthAttachmentInfo = {
				.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
				.imageView = intAttachment->vkImageView,
				.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
				.loadOp = ToVkAttachmentLoadOp(info.depthAttachment.loadOp),
				.storeOp = ToVkAttachmentStoreOp(info.depthAttachment.storeOp),
				.clearValue = {
					.depthStencil = {
						.depth = info.depthAttachment.clearDepthValue,
						.stencil = info.depthAttachment.clearStencilValue,
					},
				},
			};
			renderingInfo.pDepthAttachment = &depthAttachmentInfo;
		}

		vkCmdBeginRendering(cmdCtx->vkCmd, &renderingInfo);
	}

	void CommandBuffer::EndRendering() { vkCmdEndRendering(cmdCtx->vkCmd); }

	void CommandBuffer::SetViewport(const Viewport& viewport)
	{
		const VkViewport vkViewport = {
			.x = (fp32)viewport.offset.x,
			.y = (fp32)viewport.size.y - (fp32)viewport.offset.y,
			.width = (fp32)viewport.size.x,
			.height = -(fp32)viewport.size.y, // flip
			.minDepth = viewport.minDepth,
			.maxDepth = viewport.maxDepth,
		};
		vkCmdSetViewport(cmdCtx->vkCmd, 0, 1, &vkViewport);
	}

	void CommandBuffer::SetScissor(const Scissors& scissors)
	{
		const VkRect2D vkRect = {
			.offset = {IntCast<i32>(scissors.offset.x), IntCast<i32>(scissors.offset.y)},
			.extent = {scissors.size.x, scissors.size.y},
		};
		vkCmdSetScissor(cmdCtx->vkCmd, 0, 1, &vkRect);
	}

	void CommandBuffer::BindIndexBuffer(THandle<Buffer> buffer, EIndexType indexType, DeviceSize offset)
	{
		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);
		const IntBuffer* intBuffer = gpuContext->bufferPool.GetInternal(buffer);

		vkCmdBindIndexBuffer(cmdCtx->vkCmd, intBuffer->vkBuffer, offset, ToVkIndexType(indexType));
	}

	void CommandBuffer::DrawIndexed(const DrawIndexedInfo& drawIndexedInfo)
	{
		vkCmdDrawIndexed(
			cmdCtx->vkCmd,
			drawIndexedInfo.indexCount,
			drawIndexedInfo.instanceCount,
			drawIndexedInfo.firstIndex,
			drawIndexedInfo.vertexOffset,
			drawIndexedInfo.firstInstance
		);
	}

	void CommandBuffer::RenderImGui() { ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmdCtx->vkCmd); }

	void CommandBuffer::Dispatch(IVec3 groupCount)
	{
		check(boundPipeline);
		vkCmdDispatch(cmdCtx->vkCmd, groupCount.x, groupCount.y, groupCount.z);
	}

	void CommandBuffer::BlitWholeTexture(THandle<Texture> srcHandle, THandle<Texture> dstHandle, EFilter filter)
	{
		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);

		const Texture* srcTexture = gpuContext->texturePool.Get(srcHandle);
		const Texture* dstTexture = gpuContext->texturePool.Get(dstHandle);
		check(srcTexture && dstTexture);

		// If user provide zero as src or dst rect, fill those parameters with texture sizes.
		const URect2 srcRect = URect2(UVec2::Zero(), srcTexture->Size2D());
		const URect2 dstRect = URect2(UVec2::Zero(), dstTexture->Size2D());

		BlitTexture({
			.srcHandle = srcHandle,
			.srcRect = srcRect,
			.dstHandle = dstHandle,
			.dstRect = dstRect,
			.filter = filter,
		});
	}

	void CommandBuffer::BlitTexture(const BlitTextureInfo& info)
	{
		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);

		const Texture* srcTexture = gpuContext->texturePool.Get(info.srcHandle);
		const IntTexture* srcIntTexture = gpuContext->texturePool.GetInternal(info.srcHandle);
		const Texture* dstTexture = gpuContext->texturePool.Get(info.dstHandle);
		const IntTexture* dstIntTexture = gpuContext->texturePool.GetInternal(info.dstHandle);
		check(srcTexture && dstTexture && srcIntTexture && dstIntTexture);

		// NOTE(SS): blitting depth or stencil doesn't make sense
		check(HasDepthOrStencil(srcTexture->format) == false && HasDepthOrStencil(dstTexture->format) == false);

		const VkImageSubresourceLayers layers = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.mipLevel = 0,
			.baseArrayLayer = 0,
			.layerCount = 1,
		};

		VkImageBlit2 region = {
			.sType = VK_STRUCTURE_TYPE_IMAGE_BLIT_2,
			.srcSubresource = layers,
			.dstSubresource = layers,
		};
		region.srcOffsets[0] = ToVkOffset3D(UVec3(info.srcRect.min, 0));
		region.srcOffsets[1] = ToVkOffset3D(UVec3(info.srcRect.max, 1));
		region.dstOffsets[0] = ToVkOffset3D(UVec3(info.dstRect.min, 0));
		region.dstOffsets[1] = ToVkOffset3D(UVec3(info.dstRect.max, 1));

		const VkBlitImageInfo2 blitImageInfo = {
			.sType = VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2,
			.srcImage = srcIntTexture->vkImage,
			.srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
			.dstImage = dstIntTexture->vkImage,
			.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			.regionCount = 1,
			.pRegions = &region,
			.filter = ToVkFilter(info.filter),
		};

		vkCmdBlitImage2(cmdCtx->vkCmd, &blitImageInfo);
	}

	void CommandBuffer::ClearColorTexture(const ClearTextureInfo& info)
	{
		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);
		const IntTexture* intTexture = gpuContext->texturePool.GetInternal(info.handle);
		const Texture* texture = gpuContext->texturePool.Get(info.handle);

		check(texture && intTexture);
		check(IsColor(texture->format));

		const VkClearColorValue clearColor = {info.color.rgba.x, info.color.rgba.y, info.color.rgba.z, info.color.rgba.w};
		const VkImageSubresourceRange range = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.levelCount = VK_REMAINING_MIP_LEVELS,
			.layerCount = VK_REMAINING_ARRAY_LAYERS,
		};

		vkCmdClearColorImage(
			cmdCtx->vkCmd, intTexture->vkImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clearColor, 1, &range
		);
	}

	void CommandBuffer::CopyBuffer(THandle<Buffer> dstBuffer, THandle<Buffer> srcBuffer)
	{
		const Buffer* srcBufferPtr = gpu->Access(srcBuffer);
		const Buffer* dstBufferPtr = gpu->Access(dstBuffer);
		check(srcBufferPtr->size == dstBufferPtr->size);

		CopyBuffer({.dstBuffer = dstBuffer, .srcBuffer = srcBuffer, .size = srcBufferPtr->size});
	}

	void CommandBuffer::CopyBuffer(const CopyBufferInfo& copyBufferInfo)
	{
		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);
		const IntBuffer* intSrcBuffer = gpuContext->bufferPool.GetInternal(copyBufferInfo.srcBuffer);
		const IntBuffer* intDstBuffer = gpuContext->bufferPool.GetInternal(copyBufferInfo.dstBuffer);

		const VkBufferCopy2 bufferCopy = {
			.sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
			.srcOffset = copyBufferInfo.srcOffset,
			.dstOffset = copyBufferInfo.dstOffset,
			.size = copyBufferInfo.size,
		};

		const VkCopyBufferInfo2 vkCopyBufferInfo = {
			.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
			.srcBuffer = intSrcBuffer->vkBuffer,
			.dstBuffer = intDstBuffer->vkBuffer,
			.regionCount = 1,
			.pRegions = &bufferCopy,
		};

		vkCmdCopyBuffer2(cmdCtx->vkCmd, &vkCopyBufferInfo);
	}

	void CommandBuffer::CopyBufferToTexture(const CopyBufferToTextureInfo& info)
	{
		const DeviceContext* gpuContext = GetGpuCtx(gpu->context);
		const IntBuffer* intBuffer = gpuContext->bufferPool.GetInternal(info.buffer);
		const Texture* texture = gpuContext->texturePool.Get(info.texture);
		const IntTexture* intTexture = gpuContext->texturePool.GetInternal(info.texture);

		UVec3 texExtent = info.texExtent;
		if (info.texExtent == UVec3::Zero())
		{
			check(
				info.mipIdx == 0
				|| (IsPowerOfTwo(texture->width) && IsPowerOfTwo(texture->height) && IsPowerOfTwo(texture->depth))
			);

			texExtent.x = texture->width > 1 ? texture->width >> info.mipIdx : texture->width;
			texExtent.y = texture->height > 1 ? texture->height >> info.mipIdx : texture->height;
			texExtent.z = texture->depth > 1 ? texture->depth >> info.mipIdx : texture->depth;
		}

		const VkBufferImageCopy2 region = {
			.sType = VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2,
			.bufferOffset = info.bufOffset,
			.imageSubresource = {
				.aspectMask = GetPixelFormatAspectFlags(texture->format),
				.mipLevel = info.mipIdx,
				.baseArrayLayer = info.arrayIdx,
				.layerCount = 1,
			},
			.imageOffset = ToVkOffset3D(info.texOffset),
			.imageExtent = ToVkExtent3D(texExtent),
		};

		const VkCopyBufferToImageInfo2 copyInfo = {
			.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2,
			.srcBuffer = intBuffer->vkBuffer,
			.dstImage = intTexture->vkImage,
			.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			.regionCount = 1,
			.pRegions = &region,
		};

		vkCmdCopyBufferToImage2(cmdCtx->vkCmd, &copyInfo);
	}
} // namespace Turbo
