#include "Graphics.h"
#include "Assets/Mesh.h"
#include "Engine.h"
#include "Renderer/Renderer.h"

namespace Turbo
{
	constexpr Vec3 rectPositions[] = {
		Vec3(-1.f, -1.f, 0.f),
		Vec3( 1.f,  1.f, 0.f),
		Vec3(-1.f,  1.f, 0.f),
		Vec3( 1.f, -1.f, 0.f),
	};

	constexpr Vec2 rectUV[] = {
		Vec2(0.f, 1.f),
		Vec2(1.f, 0.f),
		Vec2(0.f, 0.f),
		Vec2(1.f, 1.f),
	};

	constexpr u16 rectIndices[] = {
		0, 1, 2,
		0, 3, 1,
	};

	Graphics* Graphics::Create(Engine* engine) { return engine->persistentMemory.Allocate<Graphics>(); }

	struct TestPushConstants
	{
		BindlessIndex positionBuffer;
		BindlessIndex uvBuffer;
	};

	void Graphics::Init(Engine* engine, GPUDevice* gpu, UVec2 frameBufferSize)
	{
		ResizeFrameBuffer(gpu, frameBufferSize);

		/* Create and fill buffers */
		{
			vertexBufferHandle = gpu->CreateBuffer({
				.flags = EBufFlags::StorageBuffer,
				.size = sizeof(rectPositions),
				.name = Name("RectVertexBuffer")
			});

			uvBufferHandle = gpu->CreateBuffer({
				.flags = EBufFlags::StorageBuffer,
				.size = sizeof(rectUV),
				.name = Name("RectUVBuffer")
			});

			indexBufferHandle = gpu->CreateBuffer({
				.flags = EBufFlags::IndexBuffer,
				.size = sizeof(rectIndices),
				.name = Name("RectIndexBuffer")
			});

			THandle<Buffer> uploadBufferHandle = gpu->CreateBuffer(
				BufferDesc::CreateUploadDesc(sizeof(rectPositions) + sizeof(rectUV) + sizeof(rectIndices))
			);
			gpu->Destroy(uploadBufferHandle);

			Buffer* uploadBuffer = gpu->Access(uploadBufferHandle);
			u8* dstAddress = (u8*)uploadBuffer->mappedAddress;
			Memcpy(dstAddress, rectPositions, sizeof(rectPositions));
			dstAddress += sizeof(rectPositions);
			Memcpy(dstAddress, rectUV, sizeof(rectUV));
			dstAddress += sizeof(rectUV);
			Memcpy(dstAddress, rectIndices, sizeof(rectIndices));

			{
				CommandBuffer* cmd = gpu->BeginImmediateSubmit();
				cmd->CopyBuffer({
					.dstBuffer = vertexBufferHandle,
					.srcBuffer = uploadBufferHandle,
					.size = sizeof(rectPositions),
				});

				cmd->CopyBuffer({
					.dstBuffer = uvBufferHandle,
					.srcBuffer = uploadBufferHandle,
					.srcOffset = sizeof(rectPositions),
					.size = sizeof(rectUV),
				});

				cmd->CopyBuffer({
					.dstBuffer = indexBufferHandle,
					.srcBuffer = uploadBufferHandle,
					.srcOffset = sizeof(rectPositions) + sizeof(rectUV),
					.size = sizeof(rectIndices),
				});

				gpu->EndImmediateSubmit();
			}
		}

		/* Create pipeline */
		{
			testPipeline = gpu->CreateGraphicsPipeline({
				.numColorAttachments = 1,
				.colorAttachmentFormats = {EPixFormat::RGBA8unorm},
				.depthStencilFormat = EPixFormat::D32sfloat,
				.blendStates = {BlendState::NoBlending()},
				.numShaderStages = 2,
				.shaderStates = {
					{EShaderStage::Vertex, Name("TestShader.glsl.vert")},
					{EShaderStage::Fragment, Name("TestShader.glsl.frag")},
				},
				.name = Name("TestShader")
			});
		}

		// TODO(SS): Remove me
		check(LoadObj(engine, "Content/Meshes/Cube.obj", mesh));
	}

	void Graphics::Shutdown(Engine* engine)
	{
		GPUDevice* gpu = engine->gpu;
		gpu->Destroy(depthTextureHandle);
		gpu->Destroy(sdrSceneColorHandle);
		gpu->Destroy(testPipeline);

		gpu->Destroy(vertexBufferHandle);
		gpu->Destroy(uvBufferHandle);
		gpu->Destroy(indexBufferHandle);

		DestroyMesh(engine->gpu, mesh);
	}

	void Graphics::Render(Engine* engine)
	{
		GPUDevice* gpu = engine->gpu;
		CommandBuffer* commandBuffer = gpu->GetCommandBuffer();

		UVec2 outputSize = gpu->Access(sdrSceneColorHandle)->Size2D();

		/* Render rect */
		commandBuffer->TextureBarrier(sdrSceneColorHandle, ETexState::Undefined, ETexState::RTVDSVWrite);
		commandBuffer->TextureBarrier(depthTextureHandle, ETexState::Undefined, ETexState::RTVDSVWrite);

		{
			commandBuffer->BeginRendering({
				.numColorAttachments = 1,
				.colorAttachments = {
					{
						.texture = sdrSceneColorHandle,
						.loadOp = ELoadOp::Clear,
						.storeOp = EStoreOp::Store,
						.clearValue = { .vec = Vec4(0.f, 0.f, 0.f, 0.f) },
					},
				},
				.depthAttachment = {
					.texture = depthTextureHandle,
					.loadOp = ELoadOp::Clear,
					.storeOp = EStoreOp::DontCare,
					.clearDepthValue = 1.f, 
					.clearStencilValue = 0
				}
			});
			commandBuffer->SetViewport({.size = outputSize});
			commandBuffer->SetScissor({.size = outputSize});

			commandBuffer->BindPipeline(testPipeline);
			commandBuffer->BindIndexBuffer(indexBufferHandle, EIndexType::u16);

			Buffer* vertexBuffer = gpu->Access(vertexBufferHandle);
			Buffer* uvBuffer = gpu->Access(uvBufferHandle);

			const TestPushConstants pushConstants = {
				.positionBuffer = vertexBuffer->bindlessIndex,
				.uvBuffer = uvBuffer->bindlessIndex,
			};
			commandBuffer->PushConstants(MakeByteView(&pushConstants));
			commandBuffer->DrawIndexed({.indexCount = arrayLen(rectIndices)});

			commandBuffer->EndRendering();
		}

		/* blit sdrSceneColor  to presentTexture */
		THandle<Texture> presentTexture = gpu->GetPresentTexture();
		commandBuffer->TextureBarrier(sdrSceneColorHandle, ETexState::RTVDSVWrite, ETexState::TransferSrc);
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
		depthTextureHandle = gpu->CreateTexture(TextureDesc::Create2D(
				newSize,
				EPixFormat::D32sfloat,
				ETexFlags::SampledImage | ETexFlags::RenderTarget,
				Name("SceneDepth")
		));

		sdrSceneColorHandle = gpu->CreateTexture(TextureDesc::Create2D(
				newSize,
				EPixFormat::RGBA8unorm,
				ETexFlags::SampledImage | ETexFlags::StorageImage | ETexFlags::RenderTarget,
				Name("SDRSceneColor")
		));
	}
}
