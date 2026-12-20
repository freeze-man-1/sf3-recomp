// The display gamma pass: what the Xbox 360's scanout does with the front buffer. Each channel is
// looked up in the 256-entry ramp the game wrote (DC_LUT_30_COLOR, through D3D at 82198080):
// pixel shader constant n holds entry n as red, green, blue. Texture 0 is the front buffer.
#include "native_common.hlsli"

#define RAMP(n) vk::RawBufferLoad<float4>(g_PushConstants.PixelShaderConstants + (n) * 16, 16)

void main(in float4 iPos : SV_Position, [[vk::location(0)]] in float2 iTexCoord0 : TEXCOORD0,
          out float4 oC0 : SV_Target0) {
  const float3 c = g_Texture2DDescriptorHeap[TEXTURE_INDEX(0)]
                       .Sample(g_SamplerDescriptorHeap[SAMPLER_INDEX(0)], iTexCoord0).rgb;
  const uint3 i = uint3(saturate(c) * 255.0 + 0.5);
  oC0 = float4(RAMP(i.r).r, RAMP(i.g).g, RAMP(i.b).b, 1.0);
}
