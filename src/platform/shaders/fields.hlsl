#include "common.hlsli"

// Smooth noise fields for backdrop and veil in a small buffer: they have no details and cost more than the rest of the menu.
// Thin lines and blotches are then drawn from them in every point of the screen.
struct Fields {
  float4 ground : SV_TARGET0;  // swirls, warm blotches, cold blotches
  float4 smoke : SV_TARGET1;   // flow and bunches of the level pattern, flow and bunches of the fog
};

Fields main(Pixel input) {
  float2 p = float2(input.uv.x * size.x / size.y, input.uv.y);
  Fields fields;
  fields.ground = float4(marble(p * 1.7, time), 0, 0, 1);
  fields.smoke = 0;
  if (style > 2.5) {
    float2 at = p * 1.3 + float2(sin(time * 0.21), cos(time * 0.17)) * 0.15;
    fields.ground.yz = float2(fbm(at + time * 0.03), fbm(at + 31.7 - time * 0.025));
  } else if (style > 1.5) {
    fields.smoke.xy = ribbon_flow(p * float2(3.2, 2.6) + 4.1, time);
  } else if (style > 0.5) {
    fields.smoke.xy = ribbon_flow(p * float2(2.4, 1.8) - float2(0, time * 0.02), time);
  }
  if (haze > 0.01) {
    float2 rising = float2(p.x * 2.6, p.y * 1.5 + time * lerp(0.05, 0.1, haze));
    rising.x += sin(p.y * 5 + time * 0.7) * 0.06 * haze;
    fields.smoke.zw = ribbon_flow(rising, time);
  }
  return fields;
}
