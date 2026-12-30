#include "imgui.h"

#include "Graphics.h"
#include "Assets/Mesh.h"
#include "Assets/Texture.h"
#include "Engine.h"
#include "Renderer/Renderer.h"
#include "Math/Matrix.h"

namespace Turbo
{
	Graphics* Graphics::Create(Engine* engine) { return engine->persistentMemory.Allocate<Graphics>(); }

	struct TestPushConstants
	{
		BindlessIndex positionBuffer;
		BindlessIndex uvBuffer;
		Mat4 matrix;
		uint textureId;
		uint samplerId;
	};

	void Graphics::Init(Engine* engine, GPUDevice* gpu, UVec2 frameBufferSize)
	{
		ResizeFrameBuffer(gpu, frameBufferSize);

		/* Create pipeline */
		{
			testPipeline = gpu->CreateGraphicsPipeline({
				.numColorAttachments = 1,
				.colorAttachmentFormats = {EPixFormat::RGBA8_unorm},
				.depthStencilFormat = EPixFormat::D32sfloat,
				.blendStates = {BlendState::NoBlending()},
				.numShaderStages = 2,
				.shaderStates = {
					{EShaderStage::Vertex, Name("TestShader"), Name("MainVS")},
					{EShaderStage::Fragment, Name("TestShader"), Name("MainPS")},
				},
				.name = Name("TestShader")
			});
		}

		// TODO(SS): Remove me
		check(LoadObj(engine, "Content/Meshes/SM_Cube.obj", mesh));
		// check(LoadObj(engine, "Content/Meshes/SM_Arrow.obj", mesh));

		testTexture = LoadTexture(engine, "Content/Textures/T_TurboRendererRGB.dds");
		check(testTexture);

		testSampler = gpu->CreateSampler({
			.name = Name("TestSampler")
		});
	}

	void Graphics::Shutdown(Engine* engine)
	{
		GPUDevice* gpu = engine->gpu;
		gpu->Destroy(depthTextureHandle);
		gpu->Destroy(sdrSceneColorHandle);
		gpu->Destroy(testPipeline);

		DestroyMesh(engine->gpu, mesh);
		gpu->Destroy(testTexture);
		gpu->Destroy(testSampler);
	}

	void Graphics::Render(GPUDevice* gpu, CommandBuffer* cmd)
	{

		/* Render rect */
		cmd->TextureBarrier(sdrSceneColorHandle, ETexState::Undefined, ETexState::RTVDSVWrite);
		cmd->TextureBarrier(depthTextureHandle, ETexState::Undefined, ETexState::RTVDSVWrite);

		{
			cmd->BeginRendering({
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

			const UVec2 outputSize = gpu->Access(sdrSceneColorHandle)->Size2D();
			cmd->SetViewport({.size = outputSize});
			cmd->SetScissor({.size = outputSize});

			cmd->BindPipeline(testPipeline);

			/* Render cube */
			{
				cmd->BindIndexBuffer(mesh.indexBuffer, EIndexType::u16);

				Buffer* vertexBuffer = gpu->Access(mesh.positionBuffer);
				Buffer* uvBuffer = gpu->Access(mesh.uvBuffer);

				// TODO(SS): remove me
				static const u64 startTime = Platform::GetRealTime();
				const fp32 time = (double)(Platform::GetRealTime() - startTime) / Platform::GetRealTimeClockPrecision() * TE_NANO;

				const Mat4 projection = Mat4::Perspective(0.01f, 100.f, DegToRad(60.f), ((fp32)outputSize.x / outputSize.y));
				const Mat4 camera = Mat4::LookAt(Vec3(0.f, -2.f, 1.f), Vec3::Zero(), Vec3::Up());
				const Mat4 model = Mat4::Rotation(Quat::FromAxisAngle(time / 3.f, Vec3::Up()));

				const Mat4 matrix = projection * camera * model;

				const TestPushConstants pushConstants = {
					.positionBuffer = vertexBuffer->bindlessIndex,
					.uvBuffer = uvBuffer->bindlessIndex,
					.matrix = matrix,
					.textureId = testTexture.GetIndex(),
					.samplerId = testSampler.GetIndex(),
				};

				cmd->PushConstants(MakeByteView(&pushConstants));
				cmd->DrawIndexed({.indexCount = mesh.indexCount});
			}

			cmd->EndRendering();
		}

		/* blit sdrSceneColor  to presentTexture */
		THandle<Texture> presentTexture = gpu->GetPresentTexture();
		cmd->TextureBarrier(sdrSceneColorHandle, ETexState::RTVDSVWrite, ETexState::TransferSrc);
		cmd->TextureBarrier(presentTexture, ETexState::Undefined, ETexState::TransferDst);
		cmd->BlitWholeTexture(sdrSceneColorHandle, presentTexture, EFilter::Nearest);
		cmd->TextureBarrier(presentTexture, ETexState::TransferDst, ETexState::AllRTVDSV);

		/* Render ImGui*/
		{
			ImGui::Render();
			cmd->BeginRendering({
				.numColorAttachments = 1,
				.colorAttachments = {
					{
						.texture = presentTexture,
						.loadOp = ELoadOp::Load,
						.storeOp = EStoreOp::Store,
					},
				}
			});
			cmd->RenderImGui();
			cmd->EndRendering();
		}

		cmd->TextureBarrier(presentTexture, ETexState::AllRTVDSV, ETexState::Present);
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
				EPixFormat::RGBA8_unorm,
				ETexFlags::SampledImage | ETexFlags::StorageImage | ETexFlags::RenderTarget,
				Name("SDRSceneColor")
		));
	}
}
