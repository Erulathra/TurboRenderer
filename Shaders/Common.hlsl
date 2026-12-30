#ifndef COMMON_HLSL
#define COMMON_HLSL

/* typedefs */
typedef uint64_t u64;
typedef uint32_t u32;

/* Bindless rendering */
#define BINDING_SAMPLED_IMAGE 0
#define BINDING_STORAGE_IMAGE 1
#define BINDING_SAMPLER       2

#define DECLARE_TEXTURE_SRV(TYPE, NAME) [[vk::binding(BINDING_SAMPLED_IMAGE, 0)]] TYPE NAME[]
#define DECLARE_TEXTURE_UAV(TYPE, FORMAT, NAME) [[vk::binding(BINDING_STORAGE_IMAGE, 0), vk::image_format(#FORMAT)]] TYPE NAME[]

[[vk::binding(BINDING_SAMPLER, 0)]]
SamplerState samplers[];

template<typename T>
T Load(u64 baseAddress) { return vk::RawBufferLoad<T>(baseAddress); }

template<typename T>
T LoadAtIndex(u64 baseAddress, uint index) { return Load<T>(baseAddress + sizeof(T) * index); }

#endif // COMMON_HLSL