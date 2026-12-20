// The interface the translated shaders use (XenosRecomp's shader_common.h, SPIR-V side), for the
// renderer's own shaders: constants in guest register layout, read through buffer addresses in
// push constants, and bindless texture and sampler heaps.
struct PushConstants {
  uint64_t VertexShaderConstants;  // 256 float4, c0-c255
  uint64_t PixelShaderConstants;   // 224 float4
  uint64_t SharedConstants;        // descriptor indices, booleans, position scale...
};
[[vk::push_constant]] ConstantBuffer<PushConstants> g_PushConstants;

Texture2D<float4> g_Texture2DDescriptorHeap[] : register(t0, space0);
SamplerState g_SamplerDescriptorHeap[] : register(s0, space3);

#define VS_CONSTANT(n) vk::RawBufferLoad<float4>(g_PushConstants.VertexShaderConstants + (n) * 16, 16)
#define g_Booleans vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 256)
#define g_HalfPixelOffset vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 264)
#define g_PositionScale vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 280)
#define TEXTURE_INDEX(s) vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + (s) * 4)
#define SAMPLER_INDEX(s) vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 192 + (s) * 4)
