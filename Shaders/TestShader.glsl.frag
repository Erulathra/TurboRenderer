#version 460

#extension GL_ARB_shading_language_include: enable

#include "Common.glsl"

DECLARE_TEXTURE_SRV(texture2D, textures);

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(push_constant, scalar) uniform PushConstants 
{
	ivec2 positionBuffer; 
	ivec2 uvBuffer; 
	mat4 matrix;
	uint textureId;
	uint samplerId;
} pc;

void main()
{
	vec3 texColor = texture(sampler2D(textures[pc.textureId], samplers[pc.samplerId]), inUV).rgb;
	outColor = vec4(texColor, 1.f);
}
