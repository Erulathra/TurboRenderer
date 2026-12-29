#include "Assets/Mesh.h"
#include "DataStructures/Arena.h"
#include "DataStructures/HashMap.h"
#include "DataStructures/Stack.h"
#include "Engine.h"
#include "Renderer/Renderer.h"
#include "String.h"

namespace Turbo
{
	constexpr u32 maxVertices = 0xFFFF;
	constexpr u32 maxIndices = maxVertices * 2;

	struct VertexId
	{
		u16 position;
		u16 normal;
		u16 uv;

		bool operator==(const VertexId& rhs) { return position == rhs.position && normal == rhs.normal && uv == rhs.uv; }
	};

	template <>
	FORCEINLINE u64 Hash(const VertexId& vertexId) 
	{
		return FNVHash(MakeConstByteView(&vertexId, sizeof(vertexId)));
	};

	bool LoadObj(Engine* engine, const char* path, Mesh& outMesh)
	{
		TURBO_LOG(Log, "Loading: \"%s\"", path);

		Arena& scratchArena = engine->scratchArena;
		scratchArena.Clear();

		/* Load */
		StringView data;
		check(Platform::LoadWholeFileText(path, scratchArena, data));

		/* Parse */
		auto* vertexLookUp = scratchArena.Allocate<TOpenHashMap<VertexId, u16, maxVertices>>();
		vertexLookUp->Init();
		auto* positions = scratchArena.Allocate<TStaticStack<Vec3, maxVertices>>();
		positions->Init();
		auto* normals = scratchArena.Allocate<TStaticStack<Vec3, maxVertices>>();
		normals->Init();
		auto* uvs = scratchArena.Allocate<TStaticStack<Vec2, maxVertices>>();
		uvs->Init();
		auto* indices = scratchArena.Allocate<TStaticStack<u16, maxIndices>>();
		indices->Init();

		bool bValid = true;

		/* Parse OBJ */
		while (data.size > 0)
		{
			StringView line = data.ChopLeftByDelimiter('\n');
			StringView initialToken = line.ChopLeftByWhiteSpace();

			if (initialToken == "v")
			{
				Vec3& position = positions->Push();
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), position.x);
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), position.y);
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), position.z);
			}
			else if (initialToken == "vn")
			{
				Vec3& normal = normals->Push();
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), normal.x);
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), normal.y);
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), normal.z);
			}
			else if (initialToken == "vt")
			{
				Vec2& texCoord = uvs->Push();
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), texCoord.x);
				bValid &= String::StrToFloat(line.ChopLeftByWhiteSpace(), texCoord.y);
			}
			else if (initialToken == "f")
			{
				for (u32 i = 0; i < 3; ++i)
				{
					StringView vertexString = line.ChopLeftByWhiteSpace();

					// NOTE(SS): For now support only v/vt/vn format.
					u64 positionIdx, normalIdx, uvIdx;
					bValid &= String::StrToUint(vertexString.ChopLeftByDelimiter('/'), positionIdx);
					bValid &= String::StrToUint(vertexString.ChopLeftByDelimiter('/'), uvIdx);
					bValid &= String::StrToUint(vertexString.ChopLeftByDelimiter('/'), normalIdx);

					const VertexId vertex = {
						.position = IntCast<u16>(positionIdx - 1),
						.normal = IntCast<u16>(normalIdx - 1),
						.uv = IntCast<u16>(uvIdx - 1),
					};

					if (u16* foundIdx = vertexLookUp->Find(vertex))
					{
						indices->Push(*foundIdx);
					}
					else
					{
						const u16 vertexIndex = vertexLookUp->Size();
						check(vertexLookUp->Add(vertex, vertexLookUp->Size()));
						indices->Push(vertexIndex);
					}
				}
			}
		}

		/* Push to GPU */
		if (bValid)
		{
			outMesh = {.indexCount = IntCast<u16>(indices->Size())};
			GPUDevice* gpu = engine->gpu;
			const StringView meshName = FilePath::GetFileName(StringView::Create(path), true);

			const u32 numVertices = vertexLookUp->Size();
			const DeviceSize positionBufSize = numVertices * sizeof(Vec3);
			const DeviceSize uvBufSize = numVertices * sizeof(Vec2);
			const DeviceSize normalBufSize = numVertices * sizeof(Vec3);
			const DeviceSize indexBufSize = indices->Size() * sizeof(u16);

			/* Allocate buffers */
			{
				MakeInlineStringBuilder(nameBuilder, 256);
				nameBuilder.AppendString(meshName);
				u64 suffixSize = nameBuilder.AppendString("_Position");

				outMesh.positionBuffer = gpu->CreateBuffer({
					.flags = EBufFlags::StorageBuffer,
					.size = positionBufSize,
					.name = Name(nameBuilder.Build()),
				});

				nameBuilder.ChopRight(suffixSize);
				suffixSize = nameBuilder.AppendString("_UV");

				outMesh.uvBuffer = gpu->CreateBuffer({
					.flags = EBufFlags::StorageBuffer,
					.size = uvBufSize,
					.name = Name(nameBuilder.Build()),
				});

				nameBuilder.ChopRight(suffixSize);
				suffixSize = nameBuilder.AppendString("_Normal");

				outMesh.normalBuffer = gpu->CreateBuffer({
					.flags = EBufFlags::StorageBuffer,
					.size = normalBufSize,
					.name = Name(nameBuilder.Build()),
				});

				nameBuilder.ChopRight(suffixSize);
				suffixSize = nameBuilder.AppendString("_Index");

				outMesh.indexBuffer = gpu->CreateBuffer({
					.flags = EBufFlags::StorageBuffer | EBufFlags::IndexBuffer,
					.size = indexBufSize,
					.name = Name(nameBuilder.Build()),
				});
			}

			const DeviceSize totalSize = vertexLookUp->Size() * (sizeof(Vec3) + sizeof(Vec2) + sizeof(Vec3)) + indices->Size() * sizeof(u16);
			THandle<Buffer> uploadBufferHandle = gpu->CreateBuffer(BufferDesc::CreateUploadDesc(totalSize));
			gpu->Destroy(uploadBufferHandle);

			/* Copy data to upload buffer */
			{
				Buffer* uploadBuffer = gpu->Access(uploadBufferHandle);
				Vec3* positionPtr = (Vec3*)uploadBuffer->mappedAddress;
				Vec2* uvPtr     = (Vec2*)((u8*)uploadBuffer->mappedAddress + positionBufSize);
				Vec3* normalPtr = (Vec3*)((u8*)uploadBuffer->mappedAddress + positionBufSize + uvBufSize);
				u16*  indexPtr  = (u16*)((u8*)uploadBuffer->mappedAddress + positionBufSize + uvBufSize + normalBufSize);

				for (auto [vertexId, index] : *vertexLookUp)
				{
					positionPtr[index] = positions->At(vertexId.position);
					uvPtr      [index] =       uvs->At(vertexId.uv);
					normalPtr  [index] =   normals->At(vertexId.normal);
				}

				Memcpy(indexPtr, indices->data, indices->Size() * sizeof(u16));
			}

			/* Fill buffers */
			{
				CommandBuffer* cmd = gpu->BeginImmediateSubmit();

				DeviceSize srcOffset = 0;
				cmd->CopyBuffer({outMesh.positionBuffer, uploadBufferHandle, 0, srcOffset, positionBufSize});
				srcOffset += positionBufSize;
				cmd->CopyBuffer({outMesh.uvBuffer, uploadBufferHandle, 0, srcOffset, uvBufSize});
				srcOffset += uvBufSize;
				cmd->CopyBuffer({outMesh.normalBuffer, uploadBufferHandle, 0, srcOffset, normalBufSize});
				srcOffset += normalBufSize;
				cmd->CopyBuffer({outMesh.indexBuffer, uploadBufferHandle, 0, srcOffset, indexBufSize});
				srcOffset += indexBufSize;

				gpu->EndImmediateSubmit();
			}
		}

		return bValid;
	}

	extern void DestroyMesh(GPUDevice* gpu, Mesh& mesh) 
	{
		gpu->Destroy(mesh.positionBuffer);
		gpu->Destroy(mesh.uvBuffer);
		gpu->Destroy(mesh.normalBuffer);
		gpu->Destroy(mesh.indexBuffer);
	}
}
