#include "common.hlsli"

// A gauge with a drink: a ragged stroke, a wave at the edge, bubbles and a gleam. amount is the filling.
float4 main(Pixel input) : SV_TARGET {
  float2 uv = input.uv;
  float2 p = float2(uv.x * size.x / size.y, uv.y);
  float ragged = 0.07 * value_noise(float2(p.x * 3.1, 2)) + 0.05 * value_noise(float2(p.x * 9.7, 8));
  float ends = 0.35 * value_noise(float2(uv.y * 9, floor(uv.x + 0.5) * 5)) / max(size.x / size.y, 1);
  float shape = smoothstep(0, 0.06, uv.y - ragged) * smoothstep(0, 0.06, 1 - uv.y - ragged);
  shape *= smoothstep(0, 0.012, uv.x - ends) * smoothstep(0, 0.012, 1 - uv.x - ends);

  float wave = (sin(uv.y * 7 + time * 3.1) + 0.6 * sin(uv.y * 13 - time * 4.3)) * 0.05 * size.y / size.x;
  float inside = smoothstep(0.004, -0.004, uv.x - amount - wave * saturate(amount * 20));
  float swirl = marble(float2(p.x * 0.8 - time * 0.12, p.y * 1.3), time);
  float3 drink = accent.rgb * (0.62 + 0.75 * swirl) * lerp(1.15, 0.7, uv.y);

  float2 bubble_space = float2(p.x * 2.2, uv.y * 2.2 + time * 0.55);
  float2 cell = floor(bubble_space);
  float2 center = float2(hash(cell + 3.1), hash(cell + 9.4)) * 0.6 + 0.2;
  float radius = 0.05 + 0.09 * hash(cell + 5.5);
  float rim = abs(length(frac(bubble_space) - center) - radius);
  drink += step(0.45, hash(cell + 1.7)) * smoothstep(0.035, 0, rim) * 0.35;
  drink += smoothstep(0.1, 0, abs(uv.y - 0.24)) * 0.16;
  drink += smoothstep(0.02, 0, amount - uv.x) * 0.25;

  float3 empty = shade.rgb * 0.55 + 0.02;
  return float4(lerp(empty, drink, inside), shape * lerp(0.82, 1, inside) * input.color.a);
}
