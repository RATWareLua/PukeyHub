#include "common.hlsli"

// Gaussian blur in one direction; size is the step in fractions of the texture.
float4 main(Pixel input) : SV_TARGET {
  static const float kWeights[5] = {0.227027, 0.194595, 0.121622, 0.054054, 0.016216};
  float3 sum = image.Sample(smooth, input.uv).rgb * kWeights[0];
  [unroll] for (int i = 1; i < 5; ++i) {
    sum += image.Sample(smooth, input.uv + size * i).rgb * kWeights[i];
    sum += image.Sample(smooth, input.uv - size * i).rgb * kWeights[i];
  }
  return float4(sum, 1);
}
