// The display gamma pass (sf3_native_gpu.cpp, ApplyDisplayGamma): one triangle over the screen.
// Positions in D3D's convention (y up), as the build's -fvk-invert-y expects.
void main(uint id : SV_VertexID, out float4 oPos : SV_Position,
          [[vk::location(0)]] out float2 oTexCoord0 : TEXCOORD0) {
  const float2 uv = float2((id << 1) & 2, id & 2);
  oTexCoord0 = uv;
  oPos = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
}
