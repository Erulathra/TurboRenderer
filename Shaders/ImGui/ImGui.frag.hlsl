struct VSOutput
{
	float4 position : SV_Position;
	float2 uv       : TEXCOORD0;
	float4 color    : COLOR0;
};

[[vk::binding(0, 0)]] Texture2D texture;
[[vk::binding(0, 1)]] SamplerState mainSampler;

[shader("pixel")]
float4 main(VSOutput vsOut) : SV_Target0
{
	return vsOut.color * texture.Sample(mainSampler, vsOut.uv);
}