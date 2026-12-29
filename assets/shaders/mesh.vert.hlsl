cbuffer TransformUniform : register(b0, space1)
{
    row_major float4x4 modelViewProjection : packoffset(c0);
    row_major float4x4 normalMatrix : packoffset(c4);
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
    float3 normal : TEXCOORD0;
    float2 texcoord : TEXCOORD1;
};

VertexOutput main(VertexInput input)
{
    VertexOutput output;
    output.position = mul(modelViewProjection, float4(input.position, 1.0));
    output.normal = mul((float3x3)normalMatrix, input.normal);
    output.texcoord = input.texcoord;
    return output;
}
