struct VertexOutput
{
    float4 position : SV_Position;
    float4 color : TEXCOORD0;
};

VertexOutput main(uint vertexId : SV_VertexID)
{
    static const float2 positions[3] =
    {
        float2(0.0, -0.62),
        float2(0.62, 0.52),
        float2(-0.62, 0.52)
    };

    static const float4 colors[3] =
    {
        float4(0.20, 0.78, 1.00, 1.0),
        float4(0.16, 0.48, 0.92, 1.0),
        float4(0.10, 0.30, 0.70, 1.0)
    };

    VertexOutput output;
    output.position = float4(positions[vertexId], 0.35, 1.0);
    output.color = colors[vertexId];
    return output;
}
