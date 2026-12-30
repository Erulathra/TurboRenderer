struct VSInput
{
	float2 position : SV_Position;
	float2 uv       : TEXCOORD0;
	float4 color    : COLOR0;
};

struct VSOutput
{
	float4 position : SV_Position;
	float2 uv       : TEXCOORD0;
	float4 color    : COLOR0;
};

struct PushConstants
{
	float2 scale;
	float2 translate;
};
[[vk::push_constant]] PushConstants pc;

[shader("vertex")]
VSOutput main(VSInput input)
{
	VSOutput output;
	output.position = float4(input.position * pc.scale + pc.translate, 0.f, 1.f);
	output.uv       = input.uv;
	output.color    = float4(pow(input.color.rgb, 2.2f), input.color.a);
	return output;
};