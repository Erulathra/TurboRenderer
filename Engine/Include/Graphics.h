#pragma once

#include "Assets/Mesh.h"

namespace Turbo
{
	struct Buffer;
	struct GPUDevice;
	struct CommandBuffer;
	struct Pipeline;
	struct Sampler;
	struct Texture;

	struct Graphics
	{
		/* Data */
		THandle<Texture> depthTextureHandle;
		THandle<Texture> sdrSceneColorHandle;

		THandle<Texture> testTexture;
		THandle<Sampler> testSampler;
		Mesh mesh;

		THandle<Pipeline> testPipeline;

		/* Layer API */
		static Graphics* Create(Engine* engine);
		void Init(Engine* engine, GPUDevice* gpu, UVec2 frameBufferSize);
		void Shutdown(Engine* engine);

		void Render(Engine* engine, GPUDevice* gpu, CommandBuffer* cmd);
		void ResizeFrameBuffer(GPUDevice* gpu, UVec2 newSize);
	};
}
