// Shared by the effects of the menu. The layout of Settings repeats ui::EffectSettings.
cbuffer Settings : register(b0) {
  float4 accent;
  float4 shade;
  float2 size;    // size of the area in pixels
  float time;
  float drunk;    // 0..1
  float amount;   // filling, hovering or opening: the meaning depends on the effect
  float heat;     // sparks
  float frost;    // frost along the edges
  float mono;     // loss of colour
  float haze;     // fog: smoke above the menu
  float style;    // pattern of the level: 0 none, 1 smoke, 2 ink, 3 blotches
  float pattern;  // how much the pattern shows
  float flash;    // negative flash when the look changes, 1 to 0
  float wave;     // wave across the menu from a drunk glass, 1 to 0
  float sorrow;   // the world fades after a lost round, 1 to 0
  float unit;     // scale of the menu
  float spare;
};

Texture2D image : register(t0);
Texture2D scene : register(t1);  // the blurred frame of the game
Texture2D noise : register(t2);  // random points, see GraphicsDx11::create_noise
Texture2D ground_field : register(t3);  // see fields.hlsl
Texture2D smoke_field : register(t4);
SamplerState smooth : register(s0);
SamplerState tiled : register(s1);

struct Pixel {
  float4 position : SV_POSITION;
  float4 color : COLOR0;
  float2 uv : TEXCOORD0;
};

// Integers, not fractions: the compiler reorders fractional factors, neighbouring noise cells get
// slightly different values, and rectangular seams appear on the background.
float hash(float2 p) {
  uint2 bits = asuint(p + 4096);
  uint mixed = (bits.x * 1597334673u) ^ (bits.y * 3812015801u);
  mixed = (mixed ^ (mixed >> 15)) * 2246822519u;
  mixed = (mixed ^ (mixed >> 13)) * 3266489917u;
  return ((mixed ^ (mixed >> 16)) >> 8) / 16777216.0;
}

float value_noise(float2 p) {
  float2 f = frac(p);
  f = f * f * (3 - 2 * f);
  float4 corners = noise.Gather(tiled, (floor(p) + 1) / 256);  // four neighbouring points in one read
  return lerp(lerp(corners.w, corners.z, f.x), lerp(corners.x, corners.y, f.x), f.y);
}

float fbm(float2 p) {
  float sum = 0;
  float weight = 0.5;
  [unroll] for (int i = 0; i < 4; ++i) {
    sum += weight * value_noise(p);
    p = p * 2.03 + 17.7;
    weight *= 0.5;
  }
  return sum;
}

// Marble swirls like on the background of the game itself: noise bent by another noise.
float marble(float2 p, float t) {
  float2 bend = float2(fbm(p + t * 0.05), fbm(p + float2(5.2, 1.3) - t * 0.04));
  return fbm(p + 2.6 * bend + float2(1.7, 9.2));
}

// Two octaves, not four: the flow has large smooth bends without small ripples.
float soft_noise(float2 p) { return value_noise(p) * 0.7 + value_noise(p * 1.9 + 17.7) * 0.3; }

// Reads a small buffer without edges between its points: a cubic spline in four samples.
float4 soft_sample(Texture2D field, float2 uv) {
  float2 points;
  field.GetDimensions(points.x, points.y);
  float2 at = uv * points - 0.5;
  float2 f = frac(at);
  at = floor(at) + 0.5;
  float2 f2 = f * f;
  float2 f3 = f2 * f;
  float2 first = (1 - f) * (1 - f) * (1 - f) / 6;
  float2 second = (4 - 6 * f2 + 3 * f3) / 6;
  float2 fourth = f3 / 6;
  float2 near = first + second;
  float2 from = (at - 1 + second / near) / points;
  float2 to = (at + 1 + fourth / (1 - near)) / points;
  float4 upper = lerp(field.SampleLevel(smooth, float2(to.x, from.y), 0), field.SampleLevel(smooth, from, 0), near.x);
  float4 lower = lerp(field.SampleLevel(smooth, to, 0), field.SampleLevel(smooth, float2(from.x, to.y), 0), near.x);
  return lerp(lower, upper, near.y);
}

// Smoke with veins, as on the drunk screen of the game. The flow: x is its level, y is where the lines gather in bunches.
float2 ribbon_flow(float2 p, float t) {
  float2 bend = float2(soft_noise(p + t * 0.05), soft_noise(p + float2(5.2, 1.3) - t * 0.04));
  float2 curl = float2(soft_noise(p + 2.2 * bend + 3.1), soft_noise(p + 2.2 * bend.yx + 8.3));
  return float2(soft_noise(p * 0.8 + 2.4 * curl), curl.x);
}

// The smoke itself from a ready flow: x is a soft filling, y is thin lines along it.
float2 ribbons(float2 flow) {
  float body = smoothstep(0.15, 0.95, 0.5 + 0.5 * sin(flow.x * 17));
  float bands = flow.x * 22;
  float per_pixel = max(fwidth(bands), 0.0001);
  float away = abs(frac(bands) - 0.5) / per_pixel;  // in pixels: a line keeps its width at any bend
  float lines = saturate(1.3 - away) * saturate(1.5 - per_pixel * 4);
  return float2(body, lines * smoothstep(0.35, 0.9, flow.y * 0.6 + body * 0.6));  // the lines go in bunches, not everywhere
}

float brightness(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }
