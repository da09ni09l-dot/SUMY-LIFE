cbuffer TransformUniform : register(b0, space1)
{
    row_major float4x4 modelViewProjection : packoffset(c0);
};

struct VertexInput
{
    float3 position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 texcoord : TEXCOORD2;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float4 color : COLOR0;
};

VertexOutput main(VertexInput input)
{
    VertexOutput output;
    output.position = mul(modelViewProjection, float4(input.position, 1.0));
    output.color = float4(0.25 + 0.65 * abs(input.normal), 1.0);
    return output;
}
