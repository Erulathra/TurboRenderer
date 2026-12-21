#pragma once

namespace Turbo
{
	struct GPUDevice;
	struct Buffer;

	struct Mesh
	{
		THandle<Buffer> positionBuffer;
		THandle<Buffer> uvBuffer;
		THandle<Buffer> normalBuffer;
		THandle<Buffer> indexBuffer;

		u16 indexCount;
	};

	/* NOTE(SS): Temporary implementation. Will be removed in the future */
	extern bool LoadObj(Engine* engine, const char* path, Mesh& outMesh);
	extern void DestroyMesh(GPUDevice* gpu, Mesh& mesh);
}
