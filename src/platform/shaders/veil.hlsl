#include "common.hlsli"

// The topmost layer of the menu, like a post effect of the game: smoke of level two, ink of level three, fog from drinks.
// It only tints what is below: text and buttons must stay readable through it.

// Puts one transparent colour over another.
float4 over(float4 under, float4 upper) {
  float alpha = upper.a + under.a * (1 - upper.a);
  return float4((upper.rgb * upper.a + under.rgb * under.a * (1 - upper.a)) / max(alpha, 0.0001), alpha);
}

// How close a point is to the edge of the screen: the middle stays clear.
float rim(float2 uv, float from, float to) { return smoothstep(from, to, length((uv - 0.5) * 2)); }

float4 level_ink(float2 uv, float2 field) {
  bool inky = style > 1.5;
  float2 flow = ribbons(field);
  float2 power = inky ? float2(0.11, 0.18) : float2(0.09, 0.09);
  return float4(accent.rgb * 0.85, dot(flow, power) * lerp(inky ? 0.12 : 0.3, 1, rim(uv, 0.55, 1.15)) * pattern);
}

float4 drunk_smoke(float2 uv, float2 field) {
  float2 smoke = ribbons(field);
  float breath = 0.5 + 0.5 * sin(time * 1.2);
  float edge = rim(uv, lerp(0.8, 0.6, haze) + 0.12 * breath, 1.4);
  float3 tint = lerp(float3(0.36, 0.03, 0.31), accent.rgb * 0.6, 0.3);
  tint = lerp(tint, brightness(tint).xxx, mono);
  float cover = edge * 0.2 + smoke.x * lerp(0.10, 0.34, edge) + smoke.y * lerp(0.05, 0.2, edge);
  return float4(tint * (0.2 + smoke.x * 0.75 + smoke.y * 0.5), haze * saturate(cover));
}

float4 main(Pixel input) : SV_TARGET {
  float4 fields = soft_sample(smoke_field, input.uv);
  float4 result = 0;
  if (haze > 0.01) result = drunk_smoke(input.uv, fields.zw);
  if (style > 0.5 && style < 2.5) result = over(result, level_ink(input.uv, fields.xy));
  return float4(result.rgb, result.a * input.color.a);
}
