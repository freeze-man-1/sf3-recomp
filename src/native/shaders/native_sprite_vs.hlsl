// The game's sprite and text vertex shader, which it compiles at start-up (so there is no
// container to translate): b0 set passes the position through (pixels, viewport transform off),
// otherwise World (c126-c128, a float4x3) then ViewProject (c4-c7). Position, texture coordinate
// and colour out.
#include "native_common.hlsli"

void main([[vk::location(0)]] in float4 iPosition0 : POSITION0,
          [[vk::location(4)]] in float4 iTexCoord0 : TEXCOORD0,
          [[vk::location(8)]] in float4 iColor0 : COLOR0,
          out float4 oPos : SV_Position,
          [[vk::location(0)]] out float4 oTexCoord0 : TEXCOORD0,
          [[vk::location(1)]] out float4 oTexCoord1 : TEXCOORD1,
          [[vk::location(2)]] out float4 oTexCoord2 : TEXCOORD2,
          [[vk::location(3)]] out float4 oTexCoord3 : TEXCOORD3,
          [[vk::location(4)]] out float4 oTexCoord4 : TEXCOORD4,
          [[vk::location(5)]] out float4 oTexCoord5 : TEXCOORD5,
          [[vk::location(6)]] out float4 oTexCoord6 : TEXCOORD6,
          [[vk::location(7)]] out float4 oTexCoord7 : TEXCOORD7,
          [[vk::location(8)]] out float4 oTexCoord8 : TEXCOORD8,
          [[vk::location(9)]] out float4 oTexCoord9 : TEXCOORD9,
          [[vk::location(10)]] out float4 oTexCoord10 : TEXCOORD10,
          [[vk::location(11)]] out float4 oTexCoord11 : TEXCOORD11,
          [[vk::location(12)]] out float4 oTexCoord12 : TEXCOORD12,
          [[vk::location(13)]] out float4 oTexCoord13 : TEXCOORD13,
          [[vk::location(14)]] out float4 oTexCoord14 : TEXCOORD14,
          [[vk::location(15)]] out float4 oTexCoord15 : TEXCOORD15,
          [[vk::location(16)]] out float4 oColor0 : COLOR0,
          [[vk::location(17)]] out float4 oColor1 : COLOR1) {
  float4 position = float4(iPosition0.xyz, 1.0);
  if (g_Booleans & 1) {
    oPos = position;
  } else {
    const float3 world = float3(dot(position, VS_CONSTANT(126)), dot(position, VS_CONSTANT(127)),
                                dot(position, VS_CONSTANT(128)));
    const float4 p = float4(world, 1.0);
    oPos = float4(dot(p, VS_CONSTANT(4)), dot(p, VS_CONSTANT(5)), dot(p, VS_CONSTANT(6)),
                  dot(p, VS_CONSTANT(7)));
  }
  oPos.xy = oPos.xy * g_PositionScale + g_HalfPixelOffset * oPos.w;
  oTexCoord0 = float4(iTexCoord0.xy, 0, 0);
  oTexCoord1 = 0; oTexCoord2 = 0; oTexCoord3 = 0; oTexCoord4 = 0; oTexCoord5 = 0;
  oTexCoord6 = 0; oTexCoord7 = 0; oTexCoord8 = 0; oTexCoord9 = 0; oTexCoord10 = 0;
  oTexCoord11 = 0; oTexCoord12 = 0; oTexCoord13 = 0; oTexCoord14 = 0; oTexCoord15 = 0;
  oColor0 = iColor0;
  oColor1 = 0;
}
