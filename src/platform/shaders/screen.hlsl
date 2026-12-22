struct Pixel {
  float4 position : SV_POSITION;
  float4 color : COLOR0;
  float2 uv : TEXCOORD0;
};

// One triangle over the whole screen.
Pixel main(uint id : SV_VertexID) {
  Pixel output;
  output.uv = float2((id << 1) & 2, id & 2);
  output.position = float4(output.uv * float2(2, -2) + float2(-1, 1), 0, 1);
  output.color = 1;
  return output;
}
