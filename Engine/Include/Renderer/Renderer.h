#pragma once

#include "DataStructures/Handle.h"
#include "Renderer/RendererHelpers.h"

namespace Turbo
{
	struct Engine;
	struct CommandBuffer;

	struct GPUDevice
	{
		/* Platform specific context. Hidden under abstraction. */
		void* context;

		/* Layer API */
		static GPUDevice* Create(Engine* engine);
		void Init(Engine* engine);
		void Shutdown(Engine* engine);

		/* Common API */
		void WaitGPUIdle();

		/* Frame to frame rendering */
		bool BeginRenderFrame();
		void EndRenderFrame();
		void FlushDestroyQueue(u32 frameInFlightIndex);

		u64 GetFrameIdx();
		CommandBuffer* GetCommandBuffer(); // Do not cache this cmd.
		THandle<Texture> GetPresentTexture();

		/* Swapchain */
		void CreateSwapchain(UVec2 frameBufferSize);
		void DestroySwapchain();
		void RecreateSwapChain(UVec2 frameBufferSize);

		void RequestSwapchainResize();
		bool ShouldRecreateSwapchain();
		UVec2 GetSurfaceSize();

		/* Immediate submit */
		CommandBuffer* BeginImmediateSubmit();
		void EndImmediateSubmit();

		/* ImGui */
		void ImGuiInit(Engine* engine);
		void ImGuiNewFrame();
		void ImGuiShutdown();

		/* Resource management */
		THandle<Texture> CreateTexture(const TextureDesc builder);
		THandle<Sampler> CreateSampler(const SamplerDesc builder);
		THandle<Buffer> CreateBuffer(const BufferDesc builder);
		THandle<Pipeline> CreateComputePipeline(const ComputePipelineDesc builder);
		THandle<Pipeline> CreateGraphicsPipeline(const GraphicsPipelineDesc builder);

		Texture* Access(THandle<Texture> handle);
		Sampler* Access(THandle<Sampler> handle);
		Buffer* Access(THandle<Buffer> handle);
		Pipeline* Access(THandle<Pipeline> handle);

		void Destroy(THandle<Texture> handle);
		void Destroy(THandle<Sampler> handle);
		void Destroy(THandle<Buffer> handle);
		void Destroy(THandle<Pipeline> handle);
	};

	struct CommandBuffer
	{
		GPUDevice* gpu;
		/* Platform specific context. Hidden under abstraction. */
		void* context;
		THandle<Pipeline> boundPipeline;

		/* API */
		void BufferBarrier(THandle<Buffer> handle, EBufState oldState, EBufState newState);
		void TextureBarrier(THandle<Texture> handle, ETexState oldState, ETexState newState);

		void BlitWholeTexture(THandle<Texture> srcHandle, THandle<Texture> dstHandle, EFilter filter = EFilter::Linear);
		void BlitTexture(const BlitTextureInfo& info);
		void ClearColorTexture(const ClearTextureInfo& info);

		void CopyBuffer(THandle<Buffer> dstBuffer, THandle<Buffer> srcBuffer);
		void CopyBuffer(const CopyBufferInfo& copyBufferInfo);
		void CopyBufferToTexture(const CopyBufferToTextureInfo& copyBufferToTextureInfo);

		void BindPipeline(THandle<Pipeline> handle);
		void PushConstants(ByteView data);

		void BeginRendering(const BeginRenderingInfo& info);
		void EndRendering();
		void SetViewport(const Viewport& viewport);
		void SetScissor(const Scissors& scissors);

		void BindIndexBuffer(THandle<Buffer> buffer, EIndexType indexType, DeviceSize offset = 0);
		void DrawIndexed(const DrawIndexedInfo& drawIndexedInfo);

		void RenderImGui();

		void Dispatch(IVec3 groupCount);
	};
} // namespace Turbo
