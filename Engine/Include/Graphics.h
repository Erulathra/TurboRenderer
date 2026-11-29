#pragma once

namespace Turbo
{
	struct GPUDevice;
	struct Pipeline;
	struct Texture;

	struct Graphics
	{
		/* Data */
		THandle<Texture> depthTextureHandle;
		THandle<Texture> sdrSceneColorHandle;
		THandle<Pipeline> testComputePipeline;

		/* Layer API */
		static Graphics* Create(Engine* engine);
		void Init(GPUDevice* gpu, UVec2 frameBufferSize);
		void Shutdown(Engine* engine);

		void Render(Engine* engine);
		void ResizeFrameBuffer(GPUDevice* gpu, UVec2 newSize);
	};
}
