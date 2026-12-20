// The FXAA pass (sf3_native_gpu.cpp, ApplyFxaa), for gpu.xenos.swap_post_effect: smooths edges on
// the final picture, after the display gamma. For each pixel: find the contrast with its four
// neighbours (no edge below the threshold), pick the edge's direction from the 3x3 luma, walk
// along the edge both ways until the luma changes, and move the sample point across the edge in
// proportion to how near the edge's end the pixel is; plus a sub-pixel blend for lone pixels.
// Texture 0 is the picture (linear, clamped). Pixel shader constants:
//   c0: 1 / width, 1 / height
//   c1: sub-pixel amount, edge threshold (relative), edge threshold (absolute), search steps
#include "native_common.hlsli"

#define CONSTANT(n) vk::RawBufferLoad<float4>(g_PushConstants.PixelShaderConstants + (n) * 16, 16)
#define PICTURE g_Texture2DDescriptorHeap[TEXTURE_INDEX(0)]
#define LINEAR g_SamplerDescriptorHeap[SAMPLER_INDEX(0)]

float3 Colour(float2 uv) { return PICTURE.SampleLevel(LINEAR, uv, 0).rgb; }
float Luma(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }
float LumaAt(float2 uv) { return Luma(Colour(uv)); }

void main(in float4 iPos : SV_Position, [[vk::location(0)]] in float2 iTexCoord0 : TEXCOORD0,
          out float4 oC0 : SV_Target0) {
  const float2 uv = iTexCoord0;
  const float2 texel = CONSTANT(0).xy;
  const float4 tuning = CONSTANT(1);
  const float3 centre = Colour(uv);
  const float lM = Luma(centre);
  const float lN = LumaAt(uv + float2(0, -texel.y));
  const float lS = LumaAt(uv + float2(0, texel.y));
  const float lW = LumaAt(uv + float2(-texel.x, 0));
  const float lE = LumaAt(uv + float2(texel.x, 0));
  const float lMax = max(lM, max(max(lN, lS), max(lW, lE)));
  const float lMin = min(lM, min(min(lN, lS), min(lW, lE)));
  const float range = lMax - lMin;
  if (range < max(tuning.z, lMax * tuning.y)) {  // no edge here
    oC0 = float4(centre, 1.0);
    return;
  }
  const float lNW = LumaAt(uv + float2(-texel.x, -texel.y));
  const float lNE = LumaAt(uv + float2(texel.x, -texel.y));
  const float lSW = LumaAt(uv + float2(-texel.x, texel.y));
  const float lSE = LumaAt(uv + float2(texel.x, texel.y));

  // Sub-pixel blend: how far the centre stands out from its neighbourhood.
  const float average = (2.0 * (lN + lS + lW + lE) + lNW + lNE + lSW + lSE) / 12.0;
  float subpixel = smoothstep(0.0, 1.0, saturate(abs(average - lM) / range));
  subpixel = subpixel * subpixel * tuning.x;

  // The edge runs horizontally when the luma changes more from row to row than column to column.
  const float rows = abs(lNW + lNE - 2.0 * lN) + 2.0 * abs(lW + lE - 2.0 * lM) +
                     abs(lSW + lSE - 2.0 * lS);
  const float columns = abs(lNW + lSW - 2.0 * lW) + 2.0 * abs(lN + lS - 2.0 * lM) +
                        abs(lNE + lSE - 2.0 * lE);
  const bool horizontal = rows >= columns;
  const float lBefore = horizontal ? lN : lW;
  const float lAfter = horizontal ? lS : lE;
  const float gBefore = abs(lBefore - lM), gAfter = abs(lAfter - lM);
  float across = horizontal ? texel.y : texel.x;  // a step across the edge, toward its other side
  float lSide;
  if (gBefore >= gAfter) {
    across = -across;
    lSide = 0.5 * (lBefore + lM);
  } else {
    lSide = 0.5 * (lAfter + lM);
  }
  const float gradient = 0.25 * max(gBefore, gAfter);

  // Walk along the edge, on the boundary between the centre and the other side, both ways.
  float2 onEdge = uv;
  if (horizontal) onEdge.y += 0.5 * across; else onEdge.x += 0.5 * across;
  const float2 along = horizontal ? float2(texel.x, 0) : float2(0, texel.y);
  float2 uv1 = onEdge - along, uv2 = onEdge + along;
  float e1 = LumaAt(uv1) - lSide, e2 = LumaAt(uv2) - lSide;
  bool done1 = abs(e1) >= gradient, done2 = abs(e2) >= gradient;
  const int steps = int(tuning.w);
  [loop] for (int i = 1; i < steps && !(done1 && done2); ++i) {
    const float stride = i < 5 ? 1.0 : (i < 6 ? 1.5 : (i < 10 ? 2.0 : (i < 11 ? 4.0 : 8.0)));
    if (!done1) {
      uv1 -= along * stride;
      e1 = LumaAt(uv1) - lSide;
      done1 = abs(e1) >= gradient;
    }
    if (!done2) {
      uv2 += along * stride;
      e2 = LumaAt(uv2) - lSide;
      done2 = abs(e2) >= gradient;
    }
  }

  // Nearer an end of the edge, sample further across it; only when that end's luma moves the
  // other way from the centre's (else the pixel is not on this edge's slope).
  const float d1 = horizontal ? uv.x - uv1.x : uv.y - uv1.y;
  const float d2 = horizontal ? uv2.x - uv.x : uv2.y - uv.y;
  const bool nearer1 = d1 < d2;
  const float shift = 0.5 - min(d1, d2) / (d1 + d2);
  const bool slope = ((nearer1 ? e1 : e2) < 0.0) != (lM < lSide);
  const float amount = max(slope ? shift : 0.0, subpixel);
  float2 final_uv = uv;
  if (horizontal) final_uv.y += amount * across; else final_uv.x += amount * across;
  oC0 = float4(Colour(final_uv), 1.0);
}
