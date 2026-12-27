#version 460

#extension GL_ARB_shading_language_include : enable

#include "Common.glsl"

layout(location = 0) out vec2 outUV;

layout(buffer_reference, scalar) readonly buffer PositionBuffer { vec3 positions[]; };
layout(buffer_reference, scalar) readonly buffer UVBuffer { vec2 uv[]; };

layout(push_constant, scalar) uniform PushConstants 
{
	PositionBuffer positionBuffer; 
	UVBuffer uvBuffer; 
	mat4 matrix;
	uint textureId;
	uint samplerId;
} pc;

void main() 
{
	vec3 position = pc.positionBuffer.positions[gl_VertexIndex]; 
	vec2 uv = pc.uvBuffer.uv[gl_VertexIndex]; 

	gl_Position = pc.matrix * vec4(position, 1.f);
	outUV = uv;
}
