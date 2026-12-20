// The game's untextured sprite pixel shader (compiled at start-up): the colour.
#include "native_common.hlsli"

void main(in float4 iPos : SV_Position, [[vk::location(16)]] in float4 iColor0 : COLOR0,
          out float4 oC0 : SV_Target0) {
  oC0 = iColor0;
}
