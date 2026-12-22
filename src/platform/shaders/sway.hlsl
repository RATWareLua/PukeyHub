#include "common.hlsli"

// A picture that floats a little; the drunker the player, the stronger.
float4 main(Pixel input) : SV_TARGET {
  float power = 0.0022 + 0.009 * drunk;
  float2 uv = input.uv + float2(sin(input.uv.y * 9 + time * 1.4), cos(input.uv.x * 8 + time * 1.1)) * power;
  float shift = 0.0008 + 0.005 * drunk;
  float4 middle = image.Sample(smooth, uv);
  float4 left = image.Sample(smooth, uv - float2(shift, 0));
  float4 right = image.Sample(smooth, uv + float2(shift, 0));
  float3 result = float3(left.r, middle.g, right.b);
  result = lerp(result, brightness(result).xxx, mono);
  float glow = 0.93 + 0.07 * sin(time * 2.1 + input.uv.x * 3) * sin(time * 0.9);
  return float4(result * glow, max(middle.a, (left.a + right.a) * 0.5)) * input.color;
}
