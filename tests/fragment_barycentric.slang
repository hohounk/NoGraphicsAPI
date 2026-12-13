[shader("vertex")]
float4 vertexMain(uint vertex_index : SV_VertexID) : SV_Position
{
    const uint corner = vertex_index % 3;
    return float4(float2((corner << 1) & 2, corner & 2) * 2.0f - 1.0f, 0.0f, 1.0f);
}

[shader("fragment")]
float4 fragmentMain(float3 barycentrics : SV_Barycentrics, uint primitive_id : SV_PrimitiveID) : SV_Target0
{
    return float4(barycentrics, float(primitive_id) / 255.0f);
}
