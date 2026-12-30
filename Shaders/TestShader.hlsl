#include "Common.hlsl"

struct VSOutput
{
	float4 pos : SV_Position;
	float2 uv  : TEXCOORD0;
};

struct PushConstants
{
	u64 positionBuffer;
	u64 uvBuffer;
	float4x4 matrix;
	uint textureId;
	uint samplerId;
};

[[vk::push_constant]]
PushConstants pc;

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID)
{
	float3 position = LoadAtIndex<float3>(pc.positionBuffer, vertexIndex);
	float2 uv       = LoadAtIndex<float2>(pc.uvBuffer, vertexIndex);

	VSOutput output;
	output.pos = mul(pc.matrix, float4(position, 1.f));
	output.uv = uv;
	
	return output;
}

DECLARE_TEXTURE_SRV(Texture2D, textures);

[shader("pixel")]
float4 MainPS(VSOutput vsOutput) : SV_Target0
{
	Texture2D albedo = textures[pc.textureId];
	SamplerState mainSampler = samplers[pc.samplerId];

	float3 texColor = albedo.Sample(mainSampler, vsOutput.uv).rgb;
	return float4(texColor, 1.f);
}