#ifndef COMMON_GLSL
#define COMMON_GLSL

#extension GL_EXT_nonuniform_qualifier: enable
#extension GL_EXT_buffer_reference: enable
#extension GL_EXT_scalar_block_layout: enable

/* Bindless rendering */

#define BINDING_SAMPLED_IMAGE 0
#define BINDING_STORAGE_IMAGE 1
#define BINDING_SAMPLER       2

#define DECLARE_TEXTURE_SRV(TYPE, FORMAT, NAME) layout(set=0, binding=BINDING_SAMPLED_IMAGE, FORMAT) uniform readonly TYPE NAME[]
#define DECLARE_TEXTURE_UAV(TYPE, FORMAT, NAME) layout(set=0, binding=BINDING_STORAGE_IMAGE, FORMAT) uniform TYPE NAME[]

layout(set=0, binding=BINDING_SAMPLER) uniform sampler Samplers[];

#endif // COMMON_GLSL