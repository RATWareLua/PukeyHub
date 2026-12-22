#include "common.hlsli"

float4 main(Pixel input) : SV_TARGET { return image.Sample(smooth, input.uv); }
