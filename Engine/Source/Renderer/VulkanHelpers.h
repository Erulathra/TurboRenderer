#pragma once

#include "volk.h"

#include "Renderer/RendererHelpers.h"

#include "String.h"
#include "DataStructures/Arena.h"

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
	StringView FlagsToString(Arena& arena, VkDebugUtilsMessageTypeFlagsEXT messageType);

	/* Enum conversions */
	FORCEINLINE VkBool32 ToVkBool(bool bValue) { return static_cast<VkBool32>(bValue); }

	FORCEINLINE VkFormat ToVkFormat(EPixFormat format)
	{
		switch (format)
		{
		case EPixFormat::Undefined: return VK_FORMAT_UNDEFINED;
		case EPixFormat::RGBA8unorm: return VK_FORMAT_R8G8B8A8_UNORM;
		case EPixFormat::RGBA8srgb: return VK_FORMAT_R8G8B8A8_SRGB;
		case EPixFormat::BGRA8srgb: return VK_FORMAT_B8G8R8A8_SRGB;
		case EPixFormat::D32sfloat: return VK_FORMAT_D32_SFLOAT;
		invalidDefaultCase;
		}

		return VK_FORMAT_UNDEFINED;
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
