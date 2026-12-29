#include "Assets/Texture.h"
#include "Engine.h"
#include "Renderer/Renderer.h"
#include "Renderer/RendererHelpers.h"

#define MAKE_FOUR_CHARACTER_CODE(A, B, C, D) (((u32)(A)) | ((u32)(B) << 8) | ((u32)(C) << 16) | ((u32)(D) << 24))

namespace Turbo 
{
	enum class EDDSHeaderFlags : u32
	{
		Caps        = 0x1,
		Height      = 0x2,
		Width       = 0x4,
		Pitch       = 0x8,
		PixelFormat = 0x1000,
		MipmapCount = 0x20000,
		LinearSize  = 0x80000,
		Depth       = 0x800000
	};

	enum class EPixelFormatFlags : u32
	{
		AlphaPixels = 0x1,
		Alpha       = 0x2,
		FourCC      = 0x4,
		RGB         = 0x40,
		YUV         = 0x200,
		Luminance   = 0x20000
	};
	DEFINE_ENUM_OPERATORS(EPixelFormatFlags)

	enum EDXGIFormat : u32
	{
		DXGI_FORMAT_UNKNOWN = 0,
		DXGI_FORMAT_BC1_UNORM_SRGB = 72,
		DXGI_FORMAT_BC3_UNORM_SRGB = 78,
		DXGI_FORMAT_BC4_UNORM = 80,
		DXGI_FORMAT_BC5_UNORM = 83,
		DXGI_FORMAT_BC6H_UF16 = 95,
		DXGI_FORMAT_BC7_UNORM_SRGB = 99,
		DXGI_FORMAT_FORCE_UINT = 0xffffffff
	};

	enum class DDSResourceDimension : u32
	{
		Unknown   = 0,
		Texture1D = 2,
		Texture2D = 3,
	};

	enum EDDSMagicNumber
	{
		DDS  = MAKE_FOUR_CHARACTER_CODE('D', 'D', 'S', ' '),

		DXT1 = MAKE_FOUR_CHARACTER_CODE('D', 'X', 'T', '1'),
		DXT5 = MAKE_FOUR_CHARACTER_CODE('D', 'X', 'T', '5'),
		BC4U = MAKE_FOUR_CHARACTER_CODE('B', 'C', '4', 'U'),
		BC5U = MAKE_FOUR_CHARACTER_CODE('B', 'C', '5', 'U'),

		DX10 = MAKE_FOUR_CHARACTER_CODE('D', 'X', '1', '0')
	};

	struct DDSPixelFormatHeader
	{
		u32 size;
		EPixelFormatFlags flags;
		u32 fourCC;
		u32 rGBBitCount;
		u32 rBitMask;
		u32 gBitMask;
		u32 bBitMask;
		u32 aBitMask;
	};

	struct DDSHeader
	{
		u32 size;
		EDDSHeaderFlags flags;
		u32 height;
		u32 width;
		u32 pitchOrLinearSize;
		u32 depth;
		u32 mipMapCount;
		u32 reserved1[11];
		DDSPixelFormatHeader pixelFormat;
		u32 caps;
		u32 caps2;
		u32 caps3;
		u32 caps4;
		u32 reserved2;
	};
	static_assert(sizeof(DDSHeader) == 124, "DDSHeader size mismatch");

	struct DDS10Header
	{
		EDXGIFormat dxgiFormat;
		DDSResourceDimension resourceDimension;
		u32 miscFlag;
		u32 arraySize;
		u32 miscFlag2;
	};
	static_assert(sizeof(DDS10Header) == 20, "DDS10Header size mismatch");

	THandle<Texture> LoadTexture(Engine* engine, const char* path) 
	{
		THandle<Texture> result;

		engine->scratchArena.Clear();

		ByteView data;
		Platform::LoadWholeFile(path, engine->scratchArena, data);

		ByteReader byteReader(data);
		const u32* ddsMagic = byteReader.Read<u32>();

		if (ddsMagic != nullptr && *ddsMagic == EDDSMagicNumber::DDS)
		{
			/* Load headers */
			const DDSHeader* ddsHeader = byteReader.ReadChecked<DDSHeader>();
			const DDS10Header* dds10Header = nullptr;

			EPixFormat pixelFormat = EPixFormat::Undefined;
			ETexType textureType = ETexType::Texture2D;
			if ((ddsHeader->pixelFormat.flags & EPixelFormatFlags::FourCC) != 0)
			{
				if (ddsHeader->pixelFormat.fourCC == EDDSMagicNumber::DX10)
				{
					dds10Header = byteReader.ReadChecked<DDS10Header>();
					switch (dds10Header->dxgiFormat)
					{
					case DXGI_FORMAT_BC1_UNORM_SRGB: pixelFormat = EPixFormat::BC1; break;
					case DXGI_FORMAT_BC3_UNORM_SRGB: pixelFormat = EPixFormat::BC3; break;
					case DXGI_FORMAT_BC4_UNORM:      pixelFormat = EPixFormat::BC4; break;
					case DXGI_FORMAT_BC5_UNORM:      pixelFormat = EPixFormat::BC5; break;
					case DXGI_FORMAT_BC6H_UF16:      pixelFormat = EPixFormat::BC6; break;
					case DXGI_FORMAT_BC7_UNORM_SRGB: pixelFormat = EPixFormat::BC7; break;
					invalidDefaultCase;
					}

					switch (dds10Header->resourceDimension)
					{
					case DDSResourceDimension::Texture1D: textureType = ETexType::Texture1D; break;
					case DDSResourceDimension::Texture2D: textureType = ETexType::Texture2D; break;
					invalidDefaultCase;
					}
				}
				else
				{
					switch (ddsHeader->pixelFormat.fourCC) 
					{
					case DXT1: pixelFormat = EPixFormat::BC1; break;
					case DXT5: pixelFormat = EPixFormat::BC3; break;
					case BC4U: pixelFormat = EPixFormat::BC4; break;
					case BC5U: pixelFormat = EPixFormat::BC5; break;
					invalidDefaultCase;
					}

					textureType = ddsHeader->height == 1 ? ETexType::Texture1D : ETexType::Texture2D;
				}
			}

			const u32 numMips = Clamp(ddsHeader->mipMapCount, 1u, 16u);

			/* Create mip maps views */
			ConstByteView mipMapsViews[16];
			u64 allMipsSize = 0;

			{
				u32 mipHeight = ddsHeader->height;
				u32 mipWidth  = ddsHeader->width;

				const u32 bitsPerPixel = GetBitsPerPixel(pixelFormat);
				const u32 bytesPerBlock = 4 * 4 * bitsPerPixel / 8;

				for (u32 mipIdx = 0; mipIdx < numMips; ++mipIdx)
				{
					const u64 mipByteSize = ((mipWidth + 3) / 4) * ((mipHeight + 3) / 4) * bytesPerBlock;
					mipMapsViews[mipIdx] = byteReader.ReadChecked(mipByteSize);
					allMipsSize += mipByteSize;

					mipHeight = mipHeight >> 1;
					mipWidth  = mipWidth  >> 1;
				}
			}

			GPUDevice* gpu = engine->gpu;

			/* Allocate upload buffer */
			THandle<Buffer> uploadBufferHandle = gpu->CreateBuffer(BufferDesc::CreateUploadDesc(allMipsSize));
			gpu->Destroy(uploadBufferHandle);

			Buffer* uploadBuffer = gpu->Access(uploadBufferHandle);
			Memcpy(uploadBuffer->mappedAddress, mipMapsViews[0].data, allMipsSize);

			/* Allocate texture */
			const StringView name = FilePath::GetFileName(StringView::Create(path), true);
			result = gpu->CreateTexture({
				.width =  IntCast<u16>(ddsHeader->width),
				.height = IntCast<u16>(ddsHeader->height),
				.numMips = IntCast<u8>(numMips),
				.flags = ETexFlags::SampledImage,
				.type = textureType,
				.format = pixelFormat,
				.name = name
			});

			/* Copy upload buffer to texture */
			{
				CommandBuffer* cmd = gpu->BeginImmediateSubmit();

				cmd->TextureBarrier(result, ETexState::Undefined, ETexState::TransferDst);

				u64 bufOffset = 0;
				for (u32 mipIdx = 0; mipIdx < numMips; ++mipIdx)
				{
					cmd->CopyBufferToTexture({
						.texture = result,
						.buffer = uploadBufferHandle,
						.bufOffset = bufOffset,
						.mipIdx = IntCast<u16>(mipIdx),
					});
					bufOffset += mipMapsViews[mipIdx].size;
				}

				cmd->TextureBarrier(result, ETexState::TransferDst, ETexState::AllSRV);

				gpu->EndImmediateSubmit();
			}
		}

		return result; 
	}
}