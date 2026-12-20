// The game's textured sprite pixel shader (compiled at start-up): sampler 0 times the colour.
#include "native_common.hlsli"

void main(in float4 iPos : SV_Position, [[vk::location(0)]] in float4 iTexCoord0 : TEXCOORD0,
          [[vk::location(16)]] in float4 iColor0 : COLOR0, out float4 oC0 : SV_Target0) {
  oC0 = g_Texture2DDescriptorHeap[TEXTURE_INDEX(0)].Sample(g_SamplerDescriptorHeap[SAMPLER_INDEX(0)],
                                                           iTexCoord0.xy) * iColor0;
}
