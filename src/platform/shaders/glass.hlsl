#include "common.hlsli"

// A glass of the game instead of a tick. amount is how much is poured: 0 an empty glass, 1 a full one.
// pattern is the stream while pouring. The level is computed here, not switched by frames, so it moves smoothly.
// Sizes are in points of the original 1200x1200 sprite, measured along its inner contour.
static const float kSide = 1200;
static const float kMiddle = 599;
static const float kFloor = 906;
static const float kFull = 574;  // surface of the drink on the sprite

float half_width(float y) { return 169 - (y - 560) * 0.2267; }

float soft_min(float a, float b, float k) {
  float h = saturate(0.5 + 0.5 * (b - a) / k);
  return lerp(b, a, h) - k * h * (1 - h);
}

// Distance to the wall of the cavity from the inside; the corners at the bottom are rounded as drawn.
float cavity(float2 at) {
  float across = abs(at.x - kMiddle);
  float side = (half_width(at.y) - across) * 0.975;
  float bottom = kFloor - 6 * (across / 60) * (across / 60) - at.y;
  float top = at.y - 550 + 24 * (across / 165) * (across / 165);
  return min(soft_min(side, bottom, 52), top);
}

float4 main(Pixel input) : SV_TARGET {
  float2 at = input.uv * kSide;
  float dot_size = max(fwidth(at.y), 1);  // how many points of the sprite are in one pixel of the screen
  float4 art = image.Sample(smooth, input.uv);
  float light = max(art.r, max(art.g, art.b));
  float pink = saturate((light - min(art.r, min(art.g, art.b))) / max(light, 0.01));

  float moving = 4 * amount * (1 - amount);
  float ripple = sin(at.x * 0.027 + time * 2.6) * (2.5 + 11 * moving) + sin(at.x * 0.052 - time * 3.7) * (1 + 6 * moving);
  float level = lerp(kFloor + 14, kFull, amount) + ripple;
  float inside = cavity(at);
  float hollow = smoothstep(0, dot_size, inside);
  float wet = hollow * smoothstep(-dot_size, dot_size, at.y - level) * saturate(amount * 40);

  // The drink of the sprite is squeezed to the current level and narrows together with the walls.
  float2 from;
  from.y = kFloor - (kFloor - at.y) * (kFloor - kFull) / max(kFloor - level, 8);
  from.y += sin(at.x * 0.02 + time * 1.7) * 5;
  from.x = kMiddle + (at.x - kMiddle) * half_width(from.y) / half_width(at.y) + sin(from.y * 0.03 + time * 1.9) * 5;
  float3 body = image.SampleBias(smooth, from / kSide, -0.5).rgb;
  float body_light = max(body.r, max(body.g, body.b));
  float body_pink = saturate((body_light - min(body.r, min(body.g, body.b))) / max(body_light, 0.01));
  float3 drink = lerp(accent.rgb * 1.1 + 0.04, 1, saturate(0.5 - body_pink)) * lerp(1.04, 0.82, saturate((at.y - level) / 330));
  drink += smoothstep(3 * dot_size, 0, abs(at.y - level - dot_size)) * 0.28;  // gleam along the surface

  // An empty glass is transparent: the walls, the gleams and the shadow at the bottom show, and the row itself behind it.
  float3 glass_tint = lerp(float3(0.62, 0.58, 0.68), lerp(1, accent.rgb, saturate(pink * 1.1)), amount);
  float3 wall = light * glass_tint;
  float shine = smoothstep(26, 8, abs(at.x - (kMiddle - half_width(at.y) * 0.62))) * smoothstep(575, 640, at.y) *
                smoothstep(860, 760, at.y);
  shine += 0.5 * smoothstep(12, 3, abs(at.x - (kMiddle + half_width(at.y) * 0.7))) * smoothstep(590, 640, at.y) *
           smoothstep(790, 720, at.y);
  float contour = smoothstep(9 + dot_size, 3, abs(inside - 2)) * step(560, at.y);
  float3 air = lerp(float3(0.55, 0.5, 0.6), float3(0.95, 0.93, 1), saturate(shine));
  float air_alpha = 0.07 + 0.10 * smoothstep(700, kFloor, at.y) + 0.38 * shine;

  float outline = art.a * smoothstep(0.12, 0.02, light);
  float4 result = float4(wall, art.a * lerp(0.62, 1, max(amount, outline)));
  result = lerp(result, float4(air, air_alpha), hollow);
  result = lerp(result, float4(lerp(float3(0.42, 0.38, 0.47), accent.rgb * 0.62, amount), 0.95), contour * 0.8 * art.a);
  result = lerp(result, float4(drink, 1), wet);

  float stream = smoothstep(9 + dot_size, 6, abs(at.x - kMiddle - sin(at.y * 0.021 - time * 11) * 4)) *
                 step(at.y, max(level, 520)) * pattern;
  result = lerp(result, float4(accent.rgb * 1.1 + 0.08, 1), stream);
  result.rgb = lerp(result.rgb, brightness(result.rgb).xxx, mono * 0.7);
  return float4(result.rgb, result.a * input.color.a);
}
