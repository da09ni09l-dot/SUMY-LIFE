cbuffer TransformUniform : register(b0, space1)
{
    row_major float4x4 modelViewProjection : packoffset(c0);
    row_major float4x4 normalMatrix : packoffset(c4);
    row_major float4x4 modelMatrix : packoffset(c8);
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
    float3 worldPosition : TEXCOORD2;
};

VertexOutput main(VertexInput input)
{
    VertexOutput output;
    const float4 localPosition = float4(input.position, 1.0);
    output.position = mul(modelViewProjection, localPosition);
    output.normal = mul((float3x3)normalMatrix, input.normal);
    output.texcoord = input.texcoord;
    output.worldPosition = mul(modelMatrix, localPosition).xyz;
    return output;
}
