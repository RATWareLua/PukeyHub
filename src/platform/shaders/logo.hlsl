#include "common.hlsli"

// The logo of the game without its three drawn flames: live ones burn instead, see ui::Decor::candles.
static const float2 kLogo = float2(1876, 1056);
static const float4 kFlames[3] = {float4(936, 97, 24, 34), float4(878, 164, 19, 21), float4(1000, 140, 19, 21)};

float4 main(Pixel input) : SV_TARGET {
  float power = 0.0012 + 0.006 * drunk;
  float2 uv = input.uv + float2(sin(input.uv.y * 9 + time * 1.4), cos(input.uv.x * 8 + time * 1.1)) * power;
  float4 art = image.Sample(smooth, uv);
  [unroll] for (int i = 0; i < 3; ++i) {
    float2 away = abs(uv * kLogo - kFlames[i].xy) / kFlames[i].zw;
    art.a *= smoothstep(0.92, 1.0, max(away.x, away.y));
  }
  art.rgb = lerp(art.rgb, brightness(art.rgb).xxx, mono);
  float glow = 0.94 + 0.06 * sin(time * 2.1 + input.uv.x * 3) * sin(time * 0.9);
  return float4(art.rgb * glow, art.a) * input.color;
}
