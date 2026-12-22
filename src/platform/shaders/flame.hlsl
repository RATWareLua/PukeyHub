#include "common.hlsli"

// The flame of a candle: a sprite of the game that sways by itself, without changing frames.
// amount is the strength: 0 out, 1 burns evenly, more is a flare. Sizes are in points of the 700x700 sprite.
static const float kSide = 700;
static const float2 kWick = float2(350, 672);

float4 main(Pixel input) : SV_TARGET {
  float2 at = input.uv * kSide;
  float4 result = 0;
  float2 arm = (at - (kWick - float2(0, 110 * amount))) / float2(150, 230);
  float halo = pow(saturate(1 - length(arm)), 2) * (0.42 + 0.08 * sin(time * 7 + input.color.r * 9)) * saturate(amount);
  float height = (kWick.y - at.y) / 300;
  float2 from = float2(at.x, kWick.y - (kWick.y - at.y) / max(amount, 0.02));
  float seed = input.color.r * 40;  // every candle has a rhythm of its own
  from.x += (value_noise(float2(seed, at.y * 0.011 + time * 2.4)) - 0.5) * 95 * saturate(height) * saturate(height);
  from.y += (value_noise(float2(seed + 9, time * 3.1)) - 0.5) * 46 * saturate(height);
  float4 art = image.Sample(smooth, from / kSide) * step(0.02, amount);
  float light = max(art.r, max(art.g, art.b));
  float pale = 1 - saturate((light - min(art.r, min(art.g, art.b))) / max(light, 0.01)) * 1.9;
  float3 fire = lerp(accent.rgb * 1.08 + 0.05, float3(1, 0.96, 0.9), saturate(pale));
  float alpha = art.a + halo * (1 - art.a);
  result.rgb = (fire * art.a + accent.rgb * halo * (1 - art.a)) / max(alpha, 0.001);
  result.a = alpha * input.color.a;
  return result;
}
