#include "Graphics.h"
#include "Engine.h"
#include "Renderer/Renderer.h"

namespace Turbo
{
	Graphics* Graphics::Create(Engine* engine) { return engine->persistentMemory.Allocate<Graphics>(); }

	struct TestPushConstants
	{
		uint outTextureId;
		IVec2 outTextureSize;
	};

	void Graphics::Init(GPUDevice* gpu, UVec2 frameBufferSize)
	{
		ResizeFrameBuffer(gpu, frameBufferSize);

		testComputePipeline = gpu->CreateComputePipeline({
			.shaderPath = Name("TestShader.glsl.comp"),
			.name = Name("testPipeline")
		});
	}

	void Graphics::Shutdown(Engine* engine)
	{
		GPUDevice* gpu = engine->gpu;
		gpu->Destroy(depthTextureHandle);
		gpu->Destroy(sdrSceneColorHandle);
		gpu->Destroy(testComputePipeline);
	}

	void Graphics::Render(Engine* engine)
	{
		GPUDevice* gpu = engine->gpu;
		CommandBuffer* commandBuffer = gpu->GetCommandBuffer();

		/* Dispatch Compute shader */
		commandBuffer->TextureBarrier(sdrSceneColorHandle, ETexState::Undefined, ETexState::UAVCompute);
		commandBuffer->BindPipeline(testComputePipeline);

		const Texture* sdrSceneColor = gpu->Access(sdrSceneColorHandle);
		const TestPushConstants pushConstants = {
			.outTextureId = sdrSceneColorHandle.GetIndex(),
			.outTextureSize = sdrSceneColor->Size2D(),
		};
		commandBuffer->PushConstants(MakeByteView(&pushConstants));
		commandBuffer->Dispatch(DivideAndRoundUp(sdrSceneColor->Size(), IVec3(8, 8, 1)));

		/* blit sdrSceneColor  to presentTexture */
		THandle<Texture> presentTexture = gpu->GetPresentTexture();
		commandBuffer->TextureBarrier(sdrSceneColorHandle, ETexState::UAVCompute, ETexState::TransferSrc);
		commandBuffer->TextureBarrier(presentTexture, ETexState::Undefined, ETexState::TransferDst);
		commandBuffer->BlitWholeTexture(sdrSceneColorHandle, presentTexture, EFilter::Nearest);
		commandBuffer->TextureBarrier(presentTexture, ETexState::TransferDst, ETexState::Present);
	}

	void Graphics::ResizeFrameBuffer(GPUDevice* gpu, UVec2 newSize)
	{
		/* Destroy old framebuffer */
		if (depthTextureHandle) { gpu->Destroy(depthTextureHandle); }
		if (sdrSceneColorHandle) { gpu->Destroy(sdrSceneColorHandle); }

		/* Create new one */
		depthTextureHandle = gpu->CreateTexture(TextureBuilder::Create2D(
				newSize,
				EPixFormat::D32sfloat,
				ETexFlags::SampledImage | ETexFlags::RenderTarget,
				Name("SceneDepth")
		));

		sdrSceneColorHandle = gpu->CreateTexture(TextureBuilder::Create2D(
				newSize,
				EPixFormat::RGBA8unorm,
				ETexFlags::SampledImage | ETexFlags::StorageImage | ETexFlags::RenderTarget,
				Name("SDRSceneColor")
		));
	}
}
