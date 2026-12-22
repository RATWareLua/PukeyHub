#include "common.hlsli"

// A brush stroke of the game in the colour of the mood. Paint slowly flows inside it,
// amount is hovering: a gleam runs along the stroke.
float4 main(Pixel input) : SV_TARGET {
  float4 art = image.Sample(smooth, input.uv);
  float value = max(art.r, max(art.g, art.b));
  float2 p = float2(input.uv.x * size.x / size.y, input.uv.y);
  float flow = marble(p * 0.9 + float2(-time * 0.05, 0), time);
  float3 paint = accent.rgb * value * lerp(0.84, 1.08, flow);
  float sweep = frac(time * 0.35) * 2.4 - 0.7;
  paint += smoothstep(0.16, 0, abs(input.uv.x + (input.uv.y - 0.5) * 0.12 - sweep)) * 0.12 * amount;
  return float4(paint, art.a * input.color.a);
}
