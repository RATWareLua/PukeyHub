#include "common.hlsli"

// Small things that are easier to compute than to draw. style picks one: 1 drips from the top, 2 icicles,
// 3 cracks from a corner, 4 the wet ring of a glass. amount is how much of it shows.

float soft_min(float a, float b, float k) {
  float h = saturate(0.5 + 0.5 * (b - a) / k);
  return lerp(b, a, h) - k * h * (1 - h);
}

// Thick drops hang from the top edge and fall off from time to time.
float4 drips(float2 at, float scale) {
  float body = at.y - 5 * scale - 3 * scale * sin(at.x / scale * 0.04);
  float step_x = 58 * scale;
  float cell = floor(at.x / step_x);
  [unroll] for (int i = -1; i <= 1; ++i) {
    float id = cell + i;
    float chance = hash(float2(id, 3));
    if (chance < 0.35) continue;
    float x = (id + 0.25 + 0.5 * hash(float2(id, 7))) * step_x;
    float grow = 0.5 + 0.5 * sin(time * 0.35 + chance * 40);
    float reach = (14 + 40 * hash(float2(id, 11)) * (0.55 + 0.45 * grow)) * scale;
    float along = clamp(at.y, 0, reach);
    float drop = length(float2(at.x - x, at.y - along)) - lerp(3.2, 5.6, saturate(at.y / reach)) * scale;
    float fall = frac(time * 0.11 + chance * 7);
    float falling = length(float2(at.x - x, (at.y - reach - fall * fall * size.y * 2.2) * 0.75)) - 3.4 * scale * step(0.02, fall);
    body = soft_min(body, min(drop, falling), 9 * scale);
  }
  float shown = smoothstep(0.8, -0.8, body);
  float3 color = accent.rgb * (0.62 + 0.3 * smoothstep(-6 * scale, 0, body));
  color += smoothstep(0.35, 0.9, sin(at.x / scale * 0.8)) * smoothstep(0, -3 * scale, body) * 0.12;
  return float4(color, shown);
}

float4 icicles(float2 at, float scale) {
  float body = 0;
  float light = 0;
  [unroll] for (int layer = 0; layer < 2; ++layer) {
    float step_x = (layer == 0 ? 37 : 23) * scale;
    float cell = floor(at.x / step_x);
    [unroll] for (int i = -1; i <= 1; ++i) {
      float id = cell + i + layer * 91;
      float x = (cell + i + 0.2 + 0.6 * hash(float2(id, 5))) * step_x;
      float reach = (10 + (layer == 0 ? 56 : 26) * pow(hash(float2(id, 9)), 1.6)) * scale;
      float width = (3.4 + 4.5 * hash(float2(id, 13))) * scale * saturate(1 - at.y / reach);
      float own = smoothstep(width, width - 1.4, abs(at.x - x)) * step(at.y, reach);
      light = max(light, own * smoothstep(0.5, 0, abs((at.x - x) / max(width, 0.5) + 0.35)));
      body = max(body, own);
    }
  }
  float rime = smoothstep(7 * scale + 5 * scale * value_noise(at / scale * 0.09), 0, at.y);
  float glint = smoothstep(0.96, 1, sin(at.x / scale * 0.021 - time * 0.8)) * 0.5;
  float3 color = lerp(float3(0.42, 0.66, 0.92), float3(0.93, 0.98, 1), saturate(light * 0.8 + rime * 0.6 + glint));
  return float4(color, max(body * 0.72, rime * 0.85));
}

static const float kRays = 7;

// Direction of a ray, in radians from the bottom edge.
float ray_angle(float id) { return (id + 0.5 + (hash(float2(id, 21)) - 0.5) * 0.75) / kRays * 1.5708; }

// Glass breaks in straight segments: rays with rare kinks and straight bridges between neighbouring rays.
float crack_lines(float2 at, float scale) {
  float2 arm = size - at;  // the blow landed in the bottom right corner
  float reach = length(arm);
  float angle = atan2(arm.y, arm.x);
  float knee = reach / (size.x * 0.13);
  float shown = 0;
  float left = floor(angle / 1.5708 * kRays - 0.5);  // the last ray before the point
  left += angle >= ray_angle(left + 1) ? 1 : 0;
  left -= angle < ray_angle(left) ? 1 : 0;
  [unroll] for (int i = 0; i <= 1; ++i) {
    float id = left + i;
    float bend = lerp(hash(float2(id, 41 + floor(knee))), hash(float2(id, 42 + floor(knee))), frac(knee)) - 0.5;
    float away = abs((angle - ray_angle(id)) * reach + bend * 26 * scale * min(knee, 1));
    float longest = size.x * (0.35 + 0.6 * hash(float2(id, 23)));
    shown = max(shown, smoothstep(1.5, 0.4, away) * smoothstep(longest, longest * 0.4, reach));
  }
  float middle = (ray_angle(left) + ray_angle(left + 1)) * 0.5;
  float ahead = reach * cos(angle - middle);
  float aside = reach * sin(angle - middle);
  [unroll] for (int ring = 0; ring < 4; ++ring) {
    float key = hash(float2(left, 31 + ring));
    float chord = size.x * (0.07 + 0.13 * ring + 0.07 * key) + aside * (key - 0.7) * 1.2;
    shown = max(shown, step(0.38, key) * smoothstep(1.4, 0.4, abs(ahead - chord)) * (0.85 - 0.17 * ring));
  }
  return shown;
}

float4 cracks(float2 at, float scale) {
  float line_here = crack_lines(at, scale);
  float shadow = crack_lines(at + 1.5, scale);
  return float4(lerp(accent.rgb * 0.5, 1, 0.75) * line_here, max(line_here * 0.34, shadow * 0.4));
}

float4 wet_ring(float2 uv) {
  float2 p = (uv - 0.5) * 2;
  float turn = atan2(p.y, p.x);
  float uneven = value_noise(float2(turn * 1.3 + 7, shade.a * 31));
  float away = abs(length(p) - 0.82 - (uneven - 0.5) * 0.05);
  float thickness = 0.035 + 0.05 * uneven;
  float stain = smoothstep(thickness, thickness * 0.4, away) * smoothstep(0.12, 0.45, uneven);
  float rim = smoothstep(0.018, 0, abs(away - thickness * 0.75));
  float pool = smoothstep(0.8, 0.3, length(p)) * 0.12;
  return float4(accent.rgb * 0.9 + 0.1, saturate(stain * 0.55 + rim * 0.4 * step(0.2, uneven) + pool));
}

float4 main(Pixel input) : SV_TARGET {
  float2 at = input.uv * size;
  float scale = max(unit, 0.4);
  float4 result = 0;
  if (style < 1.5) result = drips(at, scale);
  else if (style < 2.5) result = icicles(at, scale);
  else if (style < 3.5) result = cracks(at, scale);
  else result = wet_ring(input.uv);
  result.rgb = lerp(result.rgb, brightness(result.rgb).xxx, mono);
  return float4(result.rgb, result.a * amount * input.color.a);
}
