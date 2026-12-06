#pragma once

namespace Turbo
{
	struct Buffer;
	struct GPUDevice;
	struct Pipeline;
	struct Texture;

	struct Graphics
	{
		/* Data */
		THandle<Texture> depthTextureHandle;
		THandle<Texture> sdrSceneColorHandle;

		THandle<Buffer> vertexBufferHandle;
		THandle<Buffer> uvBufferHandle;
		THandle<Buffer> indexBufferHandle;

		THandle<Pipeline> testPipeline;

		/* Layer API */
		static Graphics* Create(Engine* engine);
		void Init(GPUDevice* gpu, UVec2 frameBufferSize);
		void Shutdown(Engine* engine);

		void Render(Engine* engine);
		void ResizeFrameBuffer(GPUDevice* gpu, UVec2 newSize);
	};
}
