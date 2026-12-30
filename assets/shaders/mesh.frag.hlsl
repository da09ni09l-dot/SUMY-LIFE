Texture2D baseColorTexture : register(t0, space2);
Texture2D normalTexture : register(t1, space2);
SamplerState baseColorSampler : register(s0, space2);
SamplerState normalSampler : register(s1, space2);

cbuffer MaterialUniform : register(b0, space3)
{
    float4 baseColorFactor : packoffset(c0);
    uint hasBaseColorTexture : packoffset(c1);
    float metallicFactor : packoffset(c1.y);
    float roughnessFactor : packoffset(c1.z);
    uint hasNormalTexture : packoffset(c1.w);
    float normalTextureScale : packoffset(c2.x);
};

struct PixelInput
{
    float4 position : SV_Position;
    float3 normal : TEXCOORD0;
    float2 texcoord : TEXCOORD1;
    float3 worldPosition : TEXCOORD2;
};

float3 fresnelSchlick(float cosine, float3 f0)
{
    const float factor = pow(1.0 - saturate(cosine), 5.0);
    return f0 + (1.0 - f0) * factor;
}

float3 applyNormalMap(PixelInput input, float3 geometricNormal)
{
    const float3 positionDx = ddx(input.worldPosition);
    const float3 positionDy = ddy(input.worldPosition);
    const float2 uvDx = ddx(input.texcoord);
    const float2 uvDy = ddy(input.texcoord);

    float3 tangent = positionDx * uvDy.y - positionDy * uvDx.y;
    tangent -= geometricNormal * dot(geometricNormal, tangent);
    const float tangentLength = length(tangent);
    if (tangentLength < 1.0e-5)
    {
        const float3 helper = abs(geometricNormal.y) < 0.95
            ? float3(0.0, 1.0, 0.0) : float3(1.0, 0.0, 0.0);
        tangent = normalize(cross(helper, geometricNormal));
    }
    else
    {
        tangent /= tangentLength;
    }

    const float3 rawBitangent = -positionDx * uvDy.x + positionDy * uvDx.x;
    const float handedness = dot(cross(geometricNormal, tangent), rawBitangent) < 0.0
        ? -1.0 : 1.0;
    const float3 bitangent = normalize(cross(geometricNormal, tangent)) * handedness;

    float3 tangentNormal = normalTexture.Sample(normalSampler, input.texcoord).xyz * 2.0 - 1.0;
    tangentNormal.xy *= normalTextureScale;
    tangentNormal = normalize(tangentNormal);
    return normalize(tangent * tangentNormal.x +
                     bitangent * tangentNormal.y +
                     geometricNormal * tangentNormal.z);
}

float4 main(PixelInput input) : SV_Target0
{
    float3 normal = normalize(input.normal);
    if (hasNormalTexture != 0)
    {
        normal = applyNormalMap(input, normal);
    }

    const float3 lightDirection = normalize(float3(0.35, 0.8, 0.45));
    // The diagnostic camera currently looks down +Z from a fixed position.
    const float3 viewDirection = float3(0.0, 0.0, 1.0);
    const float3 halfDirection = normalize(lightDirection + viewDirection);

    float4 baseColor = baseColorFactor;
    if (hasBaseColorTexture != 0)
    {
        baseColor *= baseColorTexture.Sample(baseColorSampler, input.texcoord);
    }

    const float metallic = saturate(metallicFactor);
    const float roughness = clamp(roughnessFactor, 0.045, 1.0);
    const float nDotL = saturate(dot(normal, lightDirection));
    const float nDotV = max(saturate(dot(normal, viewDirection)), 0.001);
    const float nDotH = saturate(dot(normal, halfDirection));
    const float vDotH = saturate(dot(viewDirection, halfDirection));

    // A compact GGX-inspired specular approximation for the balanced target.
    const float alpha = roughness * roughness;
    const float alphaSquared = alpha * alpha;
    const float denominator = nDotH * nDotH * (alphaSquared - 1.0) + 1.0;
    const float distribution = alphaSquared /
        max(3.14159265 * denominator * denominator, 0.001);
    const float geometryK = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    const float geometryV = nDotV / (nDotV * (1.0 - geometryK) + geometryK);
    const float geometryL = nDotL / (nDotL * (1.0 - geometryK) + geometryK);

    const float3 f0 = lerp(float3(0.04, 0.04, 0.04), baseColor.rgb, metallic);
    const float3 fresnel = fresnelSchlick(vDotH, f0);
    const float3 specular = distribution * geometryV * geometryL * fresnel /
        max(4.0 * nDotV * max(nDotL, 0.001), 0.001);
    const float3 diffuseWeight = (1.0 - fresnel) * (1.0 - metallic);
    const float3 diffuse = diffuseWeight * baseColor.rgb / 3.14159265;

    const float skyFactor = saturate(normal.y * 0.5 + 0.5);
    const float3 ambient = lerp(float3(0.055, 0.065, 0.085),
                                float3(0.22, 0.25, 0.30), skyFactor) *
                           baseColor.rgb * (1.0 - metallic);
    const float3 direct = (diffuse + specular) * nDotL * 3.0;
    return float4(ambient + direct, baseColor.a);
}
