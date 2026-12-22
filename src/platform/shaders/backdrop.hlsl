#include "common.hlsli"

float embers(float2 p) {
  float glow = 0;
  [unroll] for (int layer = 0; layer < 3; ++layer) {
    float2 q = p * (7 + layer * 5);
    q.y += time * (0.9 + layer * 0.45);
    q.x += sin(q.y * 0.7 + layer) * 0.35;
    float2 cell = floor(q);
    float4 own = noise.Gather(tiled, (cell * 2 + layer * 38 + 1) / 256);  // every cell has four points of its own
    float2 spot = own.xy * 0.7 + 0.15;
    float lit = step(0.72, own.z) * (0.6 + 0.4 * sin(time * 5 + own.w * 40));
    glow += lit * smoothstep(0.09, 0, length(frac(q) - spot));
  }
  return glow;
}

// The blotches of level four; here and there the picture tears along its lines.
float3 blotches(float2 uv, float4 ground) {
  float torn = step(0.975, hash(float2(floor(uv.y * 90), floor(time * 6))));
  if (torn > 0) ground = soft_sample(ground_field, uv + float2(0.092 * size.y / size.x, 0));
  float warm = smoothstep(0.42, 0.8, ground.y);
  float cold = smoothstep(0.45, 0.8, ground.z);
  return accent.rgb * warm * (0.16 + 0.1 * torn) + lerp(float3(0.16, 0.05, 0.42), 0.12, mono) * cold * 0.22;
}

// The blurred game under the menu, with "ink" in the colour of the mood above it.
float4 main(Pixel input) : SV_TARGET {
  float2 p = float2(input.uv.x * size.x / size.y, input.uv.y);
  bool plain = amount > 0.5;  // under the menu panel: small things cannot be seen there
  float4 ground;
  [branch] if (plain) ground = ground_field.SampleLevel(smooth, input.uv, 0);
  else ground = soft_sample(ground_field, input.uv);
  float ink = ground.x;
  float2 bend = (ink - 0.5) * float2(0.05, 0.03) * (1 + 2 * drunk);
  float3 behind = scene.SampleLevel(smooth, input.uv + bend, 0).rgb;
  behind = lerp(behind, brightness(behind).xxx, saturate(0.25 + mono));

  float veins = pow(saturate(1 - abs(frac(ink * 3.6 + time * 0.012) - 0.5) * 2.4), 3);
  float3 result = lerp(behind * 0.62, shade.rgb, 0.4);
  float own = style > 0.5 ? pattern : 0;
  result += accent.rgb * veins * lerp(0.13, 0.22, drunk) * (1 - 0.8 * own);  // with a pattern of its own the swirls are too much
  if (style > 2.5) result += blotches(input.uv, ground) * own;  // smoke and ink are in veil.hlsl, above the menu

  [branch] if (heat > 0.001 && !plain) result += lerp(accent.rgb, float3(1, 0.62, 0.25), 0.6) * embers(p) * heat;
  float edge = max(abs(input.uv.x - 0.5), abs(input.uv.y - 0.5)) * 2;
  [branch] if (frost > 0.001 && edge > 0.4 && !plain) {  // there is no ice closer to the middle
    float2 bent = p * 7 + (fbm(p * 5) - 0.5) * 3;
    float crystals = pow(saturate(1 - abs(fbm(bent * float2(1, 2.4)) * 2 - 1)), 4);
    float ice = smoothstep(0.72, 1.18, edge + crystals * 0.32);
    result += float3(0.5, 0.8, 1) * ice * (0.2 + 0.8 * crystals) * frost * 0.55;
  }

  float2 centered = input.uv - 0.5;
  result *= 1 - dot(centered, centered) * 1.25;
  result += (noise.Load(int3((input.position.xy + floor(frac(time) * 61) * float2(37, 101)) % 256, 0)).r - 0.5) * 0.018;
  return float4(result, input.color.a);
}
