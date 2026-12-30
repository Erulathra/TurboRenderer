#pragma once

#include "DataStructures/Stack.h"
#include "Math/Structures.h"
#include "String.h"

namespace Turbo
{
	// ##################################################################################
	//                                    Constants
	// ##################################################################################

	using DeviceSize = u64;
	using BindlessIndex = u64; // NOTE(SS): DeviceAddress on Vulkan

	namespace Renderer
	{
		constexpr static u32 maxTextures  = 1024;
		constexpr static u32 maxSamplers  = 128;
		constexpr static u32 maxBuffers   = 16 * 1024;
		constexpr static u32 maxPipelines = 64;

		constexpr static u32 maxColorAttachments = 8;

		constexpr static u32 maxFramesInFlight = 3;

		constexpr static DeviceSize maxUniformBufferSize = 64 * TE_KIBI;

		constexpr static u64 gpuTimeOut = 1 * TE_INV_NANO; // 1 second
	}

	// ##################################################################################
	//                                       Enums
	// ##################################################################################

	enum class ETexFlags : u8
	{
		None = 0,
		SampledImage = 1 << 1,
		StorageImage = 1 << 2,
		RenderTarget = 1 << 3,
		SwapChain = 1 << 4,
	};
	DEFINE_ENUM_OPERATORS(ETexFlags);

	enum class ETexType : u8
	{
		Texture1D,
		Texture2D,
		Texture3D
	};

	enum struct ETexState : u32
	{
		Undefined = 0,

		SRVGraphics = 1 << 0,
		SRVCompute = 1 << 1,
		SRVTraceRays = 1 << 2,

		UAVGraphics = 1 << 3,
		UAVCompute = 1 << 4,
		UAVTraceRays = 1 << 5,

		RTVDSVRead = 1 << 6,
		RTVDSVWrite = 1 << 7,

		TransferSrc = 1 << 8,
		TransferDst = 1 << 9,

		Present = 1 << 10,

		/* Derived */
		AllSRV = SRVGraphics | SRVCompute | SRVTraceRays,
		AllUAV = UAVGraphics | UAVCompute | UAVTraceRays,
		AllRTVDSV = RTVDSVRead | RTVDSVWrite,

		AllGraphics = SRVGraphics | UAVGraphics | RTVDSVRead | RTVDSVWrite,
		AllCompute = SRVCompute | UAVCompute,
		AllTransfer = TransferSrc | TransferDst,

		AllRead = AllSRV | AllUAV | RTVDSVRead | TransferSrc | Present,
		AllWrite = AllUAV | RTVDSVWrite | TransferDst,
		All = AllRead | AllWrite,
		AllShaderResource = AllSRV | AllUAV,
	};
	DEFINE_ENUM_OPERATORS(ETexState);

	enum class EPixFormat : u8
	{
		Undefined = 0,

		/* Color */
		RGBA8_unorm,
		RGBA8_srgb,
		BGRA8_srgb,

		/* Block compression */
		BC1,
		BC3,
		BC4,
		BC5,
		BC6,
		BC7,

		/* Depth-Stencil */
		D32sfloat,
	};

	enum class EFilter : u8
	{
		Nearest,
		Linear,
	};

	enum class EAddressMode : u8
	{
		Repeat = 0,
		MirroredRepeat = 1,
		ClampToEdge = 2,
		ClampToBorder = 3,
	};

	enum class EBufFlags : u8
	{
		None = 0,

		UniformBuffer = 1 << 0,
		StorageBuffer = 1 << 1,
		IndexBuffer = 1 << 2,
		IndirectBuffer = 1 << 3,
		DescriptorBuffer = 1 << 4,

		CreateMapped = 1 << 5
	};
	DEFINE_ENUM_OPERATORS(EBufFlags);

	enum struct EBufState : u32
	{
		None = 0,

		UniformGraphics = 1 << 0,
		UniformCompute = 1 << 1,
		UniformTraceRays = 1 << 2,

		SRVGraphics = 1 << 3,
		SRVCompute = 1 << 4,
		SRVTraceRays = 1 << 5,

		UAVGraphics = 1 << 6,
		UAVCompute = 1 << 7,
		UAVTraceRays = 1 << 8,

		VertexOrIndex = 1 << 9,

		IndirectDraw = 1 << 10,
		IndirectCompute = 1 << 11,
		IndirectTraceRays = 1 << 12,

		TransferSrc = 1 << 13,
		TransferDst = 1 << 14,

		AccelerationStructureBuild = 1 << 15,
		AccelerationStructureBuildScratch = 1 << 16,
		ShaderBindingTable = 1 << 17,

		/* Derived */
		AllUniform = UniformGraphics | UniformCompute | UniformTraceRays,
		AllSRV = SRVGraphics | SRVCompute | SRVTraceRays,
		AllUAV = UAVGraphics | UAVCompute | UAVTraceRays,
		AllIndirect = IndirectDraw | IndirectCompute | IndirectTraceRays,
		AllTransfer = TransferSrc | TransferDst,

		AllGraphics = UniformGraphics | SRVGraphics | UAVGraphics | VertexOrIndex | IndirectDraw,
		AllCompute = UniformCompute | SRVCompute | UAVCompute | IndirectCompute,
		AllTraceRays = UniformTraceRays | SRVTraceRays | UAVTraceRays | IndirectTraceRays,

		AllRayTracing = AllTraceRays | AccelerationStructureBuild | AccelerationStructureBuildScratch,
		AllRead = AllUniform | AllSRV | AllUAV | VertexOrIndex | AllIndirect | TransferSrc | AccelerationStructureBuild
			| ShaderBindingTable,
		AllWrite = AllUAV | TransferDst | AccelerationStructureBuildScratch,

		AllShaderResource = AllUniform | AllSRV | AllUAV,

		ShaderRead = AllUniform | AllSRV,
		ShaderWrite = AllWrite & AllShaderResource,

		All = AllRead | AllWrite
	};
	DEFINE_ENUM_OPERATORS(EBufState);

	enum struct EBindPoint : u8
	{
		Graphics,
		Compute
	};

	enum struct EShaderStage : u8
	{
		Vertex,
		Fragment,

		Compute,

		NumGraphics = Fragment + 1
	};

	enum struct ECullMode : u8
	{
		None  = 0,
		Front = 1 << 0,
		Back  = 1 << 1,
	};
	DEFINE_ENUM_OPERATORS(ECullMode)

	enum struct EPolygonMode : u8
	{
		Fill,
		Line,
		Point
	};

	enum struct EFrontFace : u8
	{
		CounterClockwise,
		Clockwise
	};

	enum struct ECompareOp : u8
	{
		Never,
		Less,
		Equal,
		LessOrEqual,
		Greater,
		NotEqual,
		GreaterOrEqual,
		Always
	};

	enum struct EBlendOp : u8
	{
		Add,
		Subtract,
		Min,
		Max
	};

	enum struct EBlendFactor : u8
	{
		Zero,
		One,
		SrcColor,
		OneMinusSrcColor,
		DstColor,
		OneMinusDstColor,
		DstAlpha,
		OneMinusDstAlpha,
		SrcAlpha,
		OneMinusSrcAlpha,
		ConstantColor,
		OneMinusConstantColor,
		ConstantAlpha,
		OneMinusConstantAlpha,
		SrcAlphaSaturate,
	};

	enum struct EColorComponent : u8
	{
		None = 0,
		R    = 1 << 0,
		G    = 1 << 1, 
		B    = 1 << 2, 
		A    = 1 << 3, 

		RGB  = R | G | B,
		RGBA = R | G | B | A,
	};
	DEFINE_ENUM_OPERATORS(EColorComponent)

	enum struct EDepthStencilFlags : u8
	{
		None             = 0,
		EnableDepthTest  = 1 << 0,
		EnableWriteDepth = 1 << 1,
		// EnableStencil    = 1 << 2
	};
	DEFINE_ENUM_OPERATORS(EDepthStencilFlags)

	enum struct EPrimitiveTopology : u8
	{
		PointList,
		LineList,
		LineStrip,
		TriangleList,
		TriangleStrip,
		TriangleFan
	};

	enum struct ELoadOp : u8
	{
		Load,
		Clear,
		DontCare
	};

	enum struct EStoreOp : u8
	{
		Store,
		DontCare
	};

	enum struct EIndexType : u8
	{
		u16,
		u32
	};

	// ##################################################################################
	//                                    Resources
	// ##################################################################################

	struct TextureDesc
	{
		u16 width = 1;
		u16 height = 1;
		u16 depth = 1;
		u8 numMips = 1;

		ETexFlags flags = ETexFlags::None;
		ETexType type = ETexType::Texture2D;
		EPixFormat format = EPixFormat::BGRA8_srgb;

		Name name = Name::None();

		/* Constructors */
		inline static TextureDesc Create2D(UVec2 size, EPixFormat format, ETexFlags flags, Name name)
		{
			return {
				.width = IntCast<u16>(size.x),
				.height = IntCast<u16>(size.y),
				.flags = flags,
				.format = format,
				.name = name,
			};
		}
	};

	struct Texture
	{
		ETexFlags flags = ETexFlags::None;
		EPixFormat format = EPixFormat::RGBA8_srgb;

		u16 width = 1;
		u16 height = 1;
		u16 depth = 1;
		u8 numMips = 1;

		Name name = Name::None();

		/* Helpers */
		FORCEINLINE UVec3 Size() const { return UVec3(width, height, depth);}
		FORCEINLINE UVec2 Size2D() const { return UVec2(width, height);}
	};

	struct SamplerDesc
	{
		EFilter minFilter = EFilter::Nearest;
		EFilter magFilter = EFilter::Nearest;
		EFilter mipFilter = EFilter::Nearest;

		EAddressMode addressMode = EAddressMode::Repeat;

		Name name = Name::None();
	};

	struct Sampler
	{
		Name name = Name::None();
	};

	struct BufferDesc
	{
		EBufFlags flags = EBufFlags::None;
		DeviceSize size = 0;
		u32 minAlignment = 0;
		Name name = Name::None();

		FORCEINLINE static BufferDesc CreateUploadDesc(DeviceSize size)
		{
			return {
				.flags = EBufFlags::CreateMapped,
				.size = size,
				.name = Name("UploadBuffer"),
			};
		}
	};

	struct Buffer
	{
		EBufFlags flags = EBufFlags::None;
		DeviceSize size = {};
		BindlessIndex bindlessIndex = {};
		void* mappedAddress = nullptr;

		Name name = Name::None();
	};

	struct ComputePipelineDesc
	{
		Name shaderPath = Name::None();
		Name name = Name::None(); 
	};

	struct ShaderStage
	{
		EShaderStage stage = EShaderStage::Fragment;
		Name shaderPath = Name::None();
		Name shaderEntryPoint = Name::None();
	};

	struct BlendState
	{
		EBlendFactor srcColorFactor = EBlendFactor::One;
		EBlendFactor dstColorFactor = EBlendFactor::One;
		EBlendOp colorOp = EBlendOp::Add;

		EBlendFactor srcAlphaFactor = EBlendFactor::One;
		EBlendFactor dstAlphaFactor = EBlendFactor::One;
		EBlendOp alphaOp = EBlendOp::Add;

		EColorComponent componentMask = EColorComponent::RGBA;

		bool bBlendEnabled = false;

		static BlendState NoBlending() { return {}; }
		static BlendState Additive()
		{
			return {
				.srcColorFactor = EBlendFactor::SrcAlpha,
				.dstColorFactor = EBlendFactor::One,
				.colorOp = EBlendOp::Add,
				.srcAlphaFactor = EBlendFactor::One,
				.dstAlphaFactor = EBlendFactor::Zero,
				.alphaOp = EBlendOp::Add,
				.bBlendEnabled = true,
			};
		}
		static BlendState Alpha()
		{
			return {
				.srcColorFactor = EBlendFactor::SrcAlpha,
				.dstColorFactor = EBlendFactor::OneMinusSrcAlpha,
				.colorOp = EBlendOp::Add,
				.srcAlphaFactor = EBlendFactor::One,
				.dstAlphaFactor = EBlendFactor::Zero,
				.alphaOp = EBlendOp::Add,
				.bBlendEnabled = true,
			};
		}
	};

	struct GraphicsPipelineDesc
	{
		ECullMode cullMode = ECullMode::Back;
		EPolygonMode polygonMode = EPolygonMode::Fill;
		EFrontFace frontFace = EFrontFace::CounterClockwise;
		EPrimitiveTopology topology = EPrimitiveTopology::TriangleList;

		ECompareOp depthCompareOp = ECompareOp::Greater;
		EDepthStencilFlags depthStencilFlags = EDepthStencilFlags::None;

		u8 numColorAttachments = 0;
		EPixFormat colorAttachmentFormats[Renderer::maxColorAttachments];
		EPixFormat depthStencilFormat = EPixFormat::Undefined;
		BlendState blendStates[Renderer::maxColorAttachments];

		u8 numShaderStages = 0;
		ShaderStage shaderStates[(u8)EShaderStage::NumGraphics];

		Name name = Name::None();
	};

	struct Pipeline
	{
		EBindPoint bindPoint = EBindPoint::Graphics;

		Name name = Name::None();
	};

	// ##################################################################################
	//                             Command buffer helpers
	// ##################################################################################

	struct BlitTextureInfo
	{
		THandle<Texture> srcHandle = {};
		URect2 srcRect = {};
		THandle<Texture> dstHandle = {};
		URect2 dstRect = {};

		EFilter filter = EFilter::Linear;
	};

	struct ClearTextureInfo
	{
		THandle<Texture> handle = {};
		Color color = Color::Black();
	};

	struct CopyBufferInfo
	{
		THandle<Buffer> dstBuffer = {};
		THandle<Buffer> srcBuffer = {};
		DeviceSize dstOffset = 0;
		DeviceSize srcOffset = 0;
		DeviceSize size = 0;
	};

	struct CopyBufferToTextureInfo
	{
		THandle<Texture> texture = {};
		THandle<Buffer> buffer = {};

		DeviceSize bufOffset = 0;

		UVec3 texOffset = 0;
		UVec3 texExtent = 0;
		u16 mipIdx = 0;
		u16 arrayIdx = 0;
	};

	struct ColorAttachmentInfo 
	{
		THandle<Texture> texture = {};
		ELoadOp loadOp = ELoadOp::Load;
		EStoreOp storeOp = EStoreOp::Store;
		union {
			Vec4 vec;
			IVec4 ivec;
			UVec4 uvec;
		} clearValue = { . ivec = IVec4(0)};
	};

	struct DepthStencilAttachmentInfo 
	{
		THandle<Texture> texture = {};
		ELoadOp loadOp = ELoadOp::Load;
		EStoreOp storeOp = EStoreOp::Store;
		fp32 clearDepthValue = 1.f;
		u32 clearStencilValue = 0;
	};

	struct BeginRenderingInfo
	{
		u32 numColorAttachments = 0;
		ColorAttachmentInfo colorAttachments[Renderer::maxColorAttachments];
		DepthStencilAttachmentInfo depthAttachment = {};
	};

	struct Viewport 
	{
		UVec2 size = UVec2::Zero();
		UVec2 offset = UVec2::Zero();
		fp32 minDepth = 0.f;
		fp32 maxDepth = 1.f;
	};

	struct Scissors 
	{
		UVec2 size = UVec2::Zero();
		UVec2 offset = UVec2::Zero();
	};

	struct DrawIndexedInfo 
	{
		u32 indexCount = 0;
		u32 instanceCount = 1;
		u32 firstIndex = 0;
		u32 vertexOffset = 0;
		u32 firstInstance = 0;
	};

	// ##################################################################################
	//                                 Helper functions
	// ##################################################################################

	constexpr bool IsColor(EPixFormat format)
	{
		switch (format)
		{
		case EPixFormat::RGBA8_unorm:
		case EPixFormat::RGBA8_srgb:
		case EPixFormat::BGRA8_srgb:
		case EPixFormat::BC1:
		case EPixFormat::BC3:
		case EPixFormat::BC4:
		case EPixFormat::BC5:
		case EPixFormat::BC6:
		case EPixFormat::BC7:
			return true;
		case EPixFormat::D32sfloat:
			return false;
		invalidDefaultCase;
		}

		return false;
	}

	constexpr bool HasDepth(EPixFormat format)
	{
		switch (format)
		{
		case EPixFormat::RGBA8_unorm:
		case EPixFormat::RGBA8_srgb:
		case EPixFormat::BGRA8_srgb:
		case EPixFormat::BC1:
		case EPixFormat::BC3:
		case EPixFormat::BC4:
		case EPixFormat::BC5:
		case EPixFormat::BC6:
		case EPixFormat::BC7:
			return false;
		case EPixFormat::D32sfloat:
			return true;
		invalidDefaultCase;
		}

		return false;
	}

	constexpr u32 GetBitsPerPixel(EPixFormat format)
	{
		switch (format) 
		{
		case EPixFormat::RGBA8_unorm:
		case EPixFormat::RGBA8_srgb:
		case EPixFormat::BGRA8_srgb:
		case EPixFormat::D32sfloat:
			return 32;
		case EPixFormat::BC3:
		case EPixFormat::BC5:
		case EPixFormat::BC6:
		case EPixFormat::BC7:
			return 8;
		case EPixFormat::BC1:
		case EPixFormat::BC4:
			return 4;
		invalidDefaultCase;
		}

		return 0;
	}

	constexpr u32 IsBlockFormat(EPixFormat format)
	{
		switch (format) 
		{
		case EPixFormat::RGBA8_unorm:
		case EPixFormat::RGBA8_srgb:
		case EPixFormat::BGRA8_srgb:
		case EPixFormat::D32sfloat:
			return false;
		case EPixFormat::BC1:
		case EPixFormat::BC3:
		case EPixFormat::BC4:
		case EPixFormat::BC5:
		case EPixFormat::BC6:
		case EPixFormat::BC7:
			return true;
		invalidDefaultCase;
		}

		return 0;
	}

	constexpr bool HasStencil(EPixFormat format) { return false; }
	constexpr bool HasDepthOrStencil(EPixFormat format) { return HasDepth(format) || HasStencil(format); }
} // namespace Turbo
