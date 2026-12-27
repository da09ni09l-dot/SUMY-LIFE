Texture2D baseColorTexture : register(t0, space2);
SamplerState baseColorSampler : register(s0, space2);

cbuffer MaterialUniform : register(b0, space3)
{
    float4 baseColorFactor : packoffset(c0);
    uint hasBaseColorTexture : packoffset(c1);
};

struct PixelInput
{
    float4 position : SV_Position;
    float3 normal : TEXCOORD0;
    float2 texcoord : TEXCOORD1;
};

float4 main(PixelInput input) : SV_Target0
{
    float3 normal = normalize(input.normal);
    float lighting = 0.25 + 0.75 * saturate(dot(normal, normalize(float3(0.35, 0.8, 0.45))));
    float4 baseColor = baseColorFactor;
    if (hasBaseColorTexture != 0)
    {
        baseColor *= baseColorTexture.Sample(baseColorSampler, input.texcoord);
    }
    return float4(baseColor.rgb * lighting, baseColor.a);
}
