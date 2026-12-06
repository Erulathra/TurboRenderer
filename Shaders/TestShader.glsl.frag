#version 460

#extension GL_ARB_shading_language_include: enable

#include "Common.glsl"

layout(location = 0) in vec3 inColor;
layout(location = 0) out vec4 outColor;

void main()
{
   outColor = vec4(inColor, 1.f);
}
