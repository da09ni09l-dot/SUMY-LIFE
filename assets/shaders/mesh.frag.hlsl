Texture2D baseColorTexture : register(t0, space2);
SamplerState baseColorSampler : register(s0, space2);

cbuffer MaterialUniform : register(b0, space3)
{
    float4 baseColorFactor : packoffset(c0);
    uint hasBaseColorTexture : packoffset(c1);
    float metallicFactor : packoffset(c1.y);
    float roughnessFactor : packoffset(c1.z);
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
    float3 lightDirection = normalize(float3(0.35, 0.8, 0.45));
    float3 viewDirection = float3(0.0, 0.0, 1.0);
    float diffuse = saturate(dot(normal, lightDirection));
    float3 halfDirection = normalize(lightDirection + viewDirection);
    float roughness = clamp(roughnessFactor, 0.04, 1.0);
    float metallic = saturate(metallicFactor);
    float specularPower = lerp(256.0, 4.0, roughness * roughness);
    float specular = pow(saturate(dot(normal, halfDirection)), specularPower);

    float4 baseColor = baseColorFactor;
    if (hasBaseColorTexture != 0)
    {
        baseColor *= baseColorTexture.Sample(baseColorSampler, input.texcoord);
    }

    float3 dielectricSpecular = float3(0.04, 0.04, 0.04);
    float3 specularColor = lerp(dielectricSpecular, baseColor.rgb, metallic);
    float3 diffuseColor = baseColor.rgb * (1.0 - metallic);
    float3 litColor = diffuseColor * (0.22 + 0.78 * diffuse) + specularColor * specular;
    return float4(litColor, baseColor.a);
}
