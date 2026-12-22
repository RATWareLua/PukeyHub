#include "common.hlsli"

// The finished layer of the menu over the game. drunk is swaying and double vision, amount is opening:
// the menu comes through as an ink blot with a burning edge.
// flash: the look of the menu has changed, the picture turns negative for a moment, as in the game when glasses clink.
float4 main(Pixel input) : SV_TARGET {
  float pulse = sin(flash * 3.14159);
  float2 uv = lerp(input.uv, 0.5, 0.018 * pulse);
  uv += float2(sin(uv.y * 8 + time * 1.3), cos(uv.x * 6 + time * 1.05)) * 0.0024 * drunk;
  float2 centered = input.uv - 0.5;
  float from_center = length(centered * float2(size.x / size.y, 1));
  float crest = (1 - wave) * 1.3;  // the crest runs from the middle to the edges
  uv += centered * sin((from_center - crest) * 42) * smoothstep(0.22, 0, abs(from_center - crest)) * 0.012 * wave;
  float4 middle = image.SampleLevel(smooth, uv, 0);
  float4 result = middle;
  [branch] if (drunk > 0.001) {
    float shift = 0.004 * drunk * dot(centered, centered);  // doubles along the edges, the middle stays readable
    result.r = lerp(middle.r, image.SampleLevel(smooth, uv - float2(shift, 0), 0).r, saturate(drunk * 4));
    result.b = lerp(middle.b, image.SampleLevel(smooth, uv + float2(shift, 0), 0).b, saturate(drunk * 4));
  }
  float3 negative = accent.rgb * (result.a - brightness(result.rgb)) * 0.7;
  result.rgb = lerp(result.rgb, negative, 0.2 * pulse);
  result.rgb = lerp(result.rgb, brightness(result.rgb) * 0.85, sorrow);
  if (amount >= 1) return result;

  float2 p = float2(input.uv.x * size.x / size.y, input.uv.y);
  float order = fbm(p * 3.2) * 0.75 + length(centered) * 0.55;
  float front = amount * 1.25 - 0.1;
  float shown = smoothstep(front, front - 0.05, order);
  float burning = smoothstep(0.07, 0, abs(order - front + 0.02)) * middle.a;
  return float4(result.rgb * shown + accent.rgb * burning, result.a * shown + burning * 0.6);
}
