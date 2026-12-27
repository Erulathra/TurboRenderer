#pragma once

#include "volk.h"

#include "Renderer/RendererHelpers.h"

#include "String.h"

namespace Turbo
{
	/* Math types conversions */
	FORCEINLINE VkExtent2D ToVkExtent2D(const IVec2& extent)
	{
		return {.width = IntCast<u32>(extent.x), .height = IntCast<u32>(extent.y)};
	}

	FORCEINLINE VkExtent2D ToVkExtent2D(const UVec2& extent)
	{
		return {.width = extent.x, .height = extent.y};
	}

	FORCEINLINE VkExtent3D ToVkExtent3D(const IVec3& extent)
	{
		return {.width = IntCast<u32>(extent.x), .height = IntCast<u32>(extent.y), .depth = IntCast<u32>(extent.z)};
	}

	FORCEINLINE VkExtent3D ToVkExtent3D(const UVec3& extent)
	{
		return {.width = extent.x, .height = extent.y, .depth = extent.z};
	}

	FORCEINLINE VkOffset3D ToVkOffset3D(const IVec3& offset)
	{
		return {.x = offset.x, .y = offset.y, .z = offset.z};
	}

	FORCEINLINE VkOffset3D ToVkOffset3D(const UVec3& offset)
	{
		return {.x = IntCast<i32>(offset.x), .y = IntCast<i32>(offset.y), .z = IntCast<i32>(offset.z)};
	}

	/* Enum to string */
	LiteralString EnumToString(VkDebugUtilsMessageTypeFlagsEXT messageType);
	void FlagsToString(StringBuilder& builder, VkDebugUtilsMessageTypeFlagsEXT messageType);

	/* Enum conversions */
	FORCEINLINE VkBool32 ToVkBool(bool bValue) { return static_cast<VkBool32>(bValue); }

	FORCEINLINE VkFormat ToVkFormat(EPixFormat format)
	{
		switch (format)
		{
		case EPixFormat::Undefined: return VK_FORMAT_UNDEFINED;
		case EPixFormat::RGBA8_unorm: return VK_FORMAT_R8G8B8A8_UNORM;
		case EPixFormat::RGBA8_srgb: return VK_FORMAT_R8G8B8A8_SRGB;
		case EPixFormat::BGRA8_srgb: return VK_FORMAT_B8G8R8A8_SRGB;
		case EPixFormat::D32sfloat: return VK_FORMAT_D32_SFLOAT;

		case EPixFormat::BC1: return VK_FORMAT_BC1_RGB_SRGB_BLOCK;
		case EPixFormat::BC3: return VK_FORMAT_BC3_SRGB_BLOCK;
		case EPixFormat::BC4: return VK_FORMAT_BC4_UNORM_BLOCK;
		case EPixFormat::BC5: return VK_FORMAT_BC5_UNORM_BLOCK;
		case EPixFormat::BC6: return VK_FORMAT_BC6H_UFLOAT_BLOCK;
		case EPixFormat::BC7: return VK_FORMAT_BC7_SRGB_BLOCK;
		invalidDefaultCase;
		}

		return VK_FORMAT_UNDEFINED;
	}

	FORCEINLINE VkImageAspectFlagBits GetPixelFormatAspectFlags(EPixFormat format)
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
			return VK_IMAGE_ASPECT_COLOR_BIT;
		case EPixFormat::D32sfloat:
			return VK_IMAGE_ASPECT_DEPTH_BIT;
		invalidDefaultCase;
		}

		return {};
	}

	FORCEINLINE VkImageType ToVkImageType(ETexType type)
	{
		switch (type)
		{
		case ETexType::Texture1D: return VK_IMAGE_TYPE_1D;
		case ETexType::Texture2D: return VK_IMAGE_TYPE_2D;
		case ETexType::Texture3D: return VK_IMAGE_TYPE_3D;
		invalidDefaultCase;
		}

		return VK_IMAGE_TYPE_2D;
	}

	FORCEINLINE VkImageViewType ToVkImageViewType(ETexType type)
	{
		switch (type)
		{
		case ETexType::Texture1D: return VK_IMAGE_VIEW_TYPE_1D;
		case ETexType::Texture2D: return VK_IMAGE_VIEW_TYPE_2D;
		case ETexType::Texture3D: return VK_IMAGE_VIEW_TYPE_3D;
		invalidDefaultCase;
		}

		return VK_IMAGE_VIEW_TYPE_2D;
	}

	FORCEINLINE VkFilter ToVkFilter(EFilter filter)
	{
		switch (filter)
		{
		case EFilter::Nearest: return VK_FILTER_NEAREST;
		case EFilter::Linear: return VK_FILTER_LINEAR;
		invalidDefaultCase;
		}

		return VK_FILTER_NEAREST;
	}

	FORCEINLINE VkSamplerMipmapMode ToVkSamplerMipmapMode(EFilter filter)
	{
		switch (filter)
		{
		case EFilter::Nearest: return VK_SAMPLER_MIPMAP_MODE_NEAREST;
		case EFilter::Linear: return VK_SAMPLER_MIPMAP_MODE_LINEAR;
		invalidDefaultCase;
		}

		return VK_SAMPLER_MIPMAP_MODE_NEAREST;
	}
	
	FORCEINLINE VkSamplerAddressMode ToVkSamplerAddressMode(EAddressMode addressMode)
	{
		switch (addressMode) 
		{
		case EAddressMode::Repeat: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		case EAddressMode::MirroredRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
		case EAddressMode::ClampToEdge: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		case EAddressMode::ClampToBorder: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		invalidDefaultCase;
		}

		return VK_SAMPLER_ADDRESS_MODE_REPEAT;
	}

	FORCEINLINE VkPipelineBindPoint ToVkPipelineBindPoint(EBindPoint bindPoint)
	{
		switch (bindPoint)
		{
		case EBindPoint::Graphics: return VK_PIPELINE_BIND_POINT_GRAPHICS;
		case EBindPoint::Compute: return VK_PIPELINE_BIND_POINT_COMPUTE;
		invalidDefaultCase;
		}
	}

	FORCEINLINE VkShaderStageFlagBits ToVkShaderStageFlags(EShaderStage stage)
	{
		switch (stage)
		{
		case EShaderStage::Vertex: return VK_SHADER_STAGE_VERTEX_BIT;
		case EShaderStage::Fragment: return VK_SHADER_STAGE_FRAGMENT_BIT;
		case EShaderStage::Compute: return VK_SHADER_STAGE_COMPUTE_BIT;
		invalidDefaultCase;
		}
	}

	FORCEINLINE VkPrimitiveTopology ToVkPrimitiveTopology(EPrimitiveTopology topology)
	{
		switch (topology)
		{
		case EPrimitiveTopology::PointList: return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
		case EPrimitiveTopology::LineList: return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		case EPrimitiveTopology::LineStrip: return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
		case EPrimitiveTopology::TriangleList: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		case EPrimitiveTopology::TriangleStrip: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
		case EPrimitiveTopology::TriangleFan: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
		invalidDefaultCase;
		}

		return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	};

	FORCEINLINE VkBlendFactor ToVkBlendFactor(EBlendFactor blendFactor)
	{
		switch (blendFactor)
		{
		case EBlendFactor::Zero: return VK_BLEND_FACTOR_ZERO;
		case EBlendFactor::One: return VK_BLEND_FACTOR_ONE;
		case EBlendFactor::SrcColor: return VK_BLEND_FACTOR_SRC_COLOR;
		case EBlendFactor::OneMinusSrcColor: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
		case EBlendFactor::DstColor: return VK_BLEND_FACTOR_DST_COLOR;
		case EBlendFactor::OneMinusDstColor: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
		case EBlendFactor::DstAlpha: return VK_BLEND_FACTOR_DST_ALPHA;
		case EBlendFactor::OneMinusDstAlpha: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
		case EBlendFactor::SrcAlpha: return VK_BLEND_FACTOR_SRC_ALPHA;
		case EBlendFactor::OneMinusSrcAlpha: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		case EBlendFactor::ConstantColor: return VK_BLEND_FACTOR_CONSTANT_COLOR;
		case EBlendFactor::OneMinusConstantColor: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
		case EBlendFactor::ConstantAlpha: return VK_BLEND_FACTOR_CONSTANT_ALPHA;
		case EBlendFactor::OneMinusConstantAlpha: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
		case EBlendFactor::SrcAlphaSaturate: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
		invalidDefaultCase;
		}

		return VK_BLEND_FACTOR_ONE;
	}

	FORCEINLINE VkBlendOp ToVkBlendOp(EBlendOp blendOp)
	{
		switch (blendOp)
		{
		case EBlendOp::Add: return VK_BLEND_OP_ADD;
		case EBlendOp::Subtract: return VK_BLEND_OP_SUBTRACT;
		case EBlendOp::Min: return VK_BLEND_OP_MIN;
		case EBlendOp::Max: return VK_BLEND_OP_MAX;
		invalidDefaultCase;
		}

		return VK_BLEND_OP_ADD;
	}

	FORCEINLINE VkCompareOp ToVkCompareOp(ECompareOp compareOp)
	{
		switch (compareOp)
		{
		case ECompareOp::Never: return VK_COMPARE_OP_NEVER;
		case ECompareOp::Less: return VK_COMPARE_OP_LESS;
		case ECompareOp::Equal: return VK_COMPARE_OP_EQUAL;
		case ECompareOp::LessOrEqual: return VK_COMPARE_OP_LESS_OR_EQUAL;
		case ECompareOp::Greater: return VK_COMPARE_OP_GREATER;
		case ECompareOp::NotEqual: return VK_COMPARE_OP_NOT_EQUAL;
		case ECompareOp::GreaterOrEqual: return VK_COMPARE_OP_GREATER_OR_EQUAL;
		case ECompareOp::Always: return VK_COMPARE_OP_ALWAYS;
		invalidDefaultCase;
		}

		return VK_COMPARE_OP_GREATER;
	}

	FORCEINLINE VkColorComponentFlags ToVkColorWriteMask(EColorComponent components)
	{
		VkColorComponentFlags result = 0;
		if ((components & EColorComponent::R) != 0)
		{
			result |= VK_COLOR_COMPONENT_R_BIT;
		}
		if ((components & EColorComponent::G) != 0)
		{
			result |= VK_COLOR_COMPONENT_G_BIT;
		}
		if ((components & EColorComponent::B) != 0)
		{
			result |= VK_COLOR_COMPONENT_B_BIT;
		}
		if ((components & EColorComponent::A) != 0)
		{
			result |= VK_COLOR_COMPONENT_A_BIT;
		}

		return result;
	}

	FORCEINLINE VkPolygonMode ToVkPolygonMode(EPolygonMode polygonMode)
	{
		switch (polygonMode)
		{
		case EPolygonMode::Fill: return VK_POLYGON_MODE_FILL;
		case EPolygonMode::Line: return VK_POLYGON_MODE_LINE;
		case EPolygonMode::Point: return VK_POLYGON_MODE_POINT;
		invalidDefaultCase;
		}

		return VK_POLYGON_MODE_FILL;
	}

	FORCEINLINE VkCullModeFlags ToVkCullModeFlags(ECullMode cullMode)
	{
		VkCullModeFlags result = 0;
		if ((cullMode & ECullMode::Front) != 0)
		{
			result |= VK_CULL_MODE_FRONT_BIT;
		}
		if ((cullMode & ECullMode::Back) != 0)
		{
			result |= VK_CULL_MODE_BACK_BIT;
		}

		return result;
	}

	FORCEINLINE VkFrontFace ToVkFrontFace(EFrontFace frontFace)
	{
		switch (frontFace)
		{
		case EFrontFace::CounterClockwise: return VK_FRONT_FACE_COUNTER_CLOCKWISE;
		case EFrontFace::Clockwise: return VK_FRONT_FACE_CLOCKWISE;
		invalidDefaultCase;
		}

		return VK_FRONT_FACE_COUNTER_CLOCKWISE;
	}

	FORCEINLINE VkAttachmentLoadOp ToVkAttachmentLoadOp(ELoadOp loadOp)
	{
		switch (loadOp)
		{
		case ELoadOp::Load: return VK_ATTACHMENT_LOAD_OP_LOAD;
		case ELoadOp::Clear: return VK_ATTACHMENT_LOAD_OP_CLEAR;
		case ELoadOp::DontCare: return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		invalidDefaultCase;
		}

		return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	}

	FORCEINLINE VkAttachmentStoreOp ToVkAttachmentStoreOp(EStoreOp storeOp)
	{
		switch (storeOp)
		{
		case EStoreOp::Store: return VK_ATTACHMENT_STORE_OP_STORE;
		case EStoreOp::DontCare: return VK_ATTACHMENT_STORE_OP_DONT_CARE;
		invalidDefaultCase;
		}

		return VK_ATTACHMENT_STORE_OP_DONT_CARE;
	}

	FORCEINLINE VkIndexType ToVkIndexType(EIndexType indexType)
	{
		switch (indexType)
		{
		case EIndexType::u16: return VK_INDEX_TYPE_UINT16;
		case EIndexType::u32: return VK_INDEX_TYPE_UINT32;
		invalidDefaultCase;
		}

		return VK_INDEX_TYPE_UINT32;
	}

	void FindStageAccess(EBufState state, VkPipelineStageFlagBits2& outStage, VkAccessFlagBits2& outAccess);
	void FindStageAccess(ETexState state, EPixFormat format, VkPipelineStageFlagBits2& outStage, VkAccessFlagBits2& outAccess);
	VkImageLayout FindLayout(ETexState state, EPixFormat format);
}
