
struct FullTextureVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};


FullTextureVertex main(uint aVertexIndex : SV_VertexID)
{
    const float4 pos[4] =
    {
        float4(-1, -1, 0, 1),
        float4(-1, 1, 0, 1),
        float4(1, -1, 0, 1),
        float4(1, 1, 0, 1)
    };
    const float2 uv[4] =
    {
        float2(0.0f, 1.0f),
        float2(0.0f, 0.0f),
        float2(1.0f, 1.0f),
        float2(1.0f, 0.0f),
    };
    FullTextureVertex returnValue;
    returnValue.position = pos[aVertexIndex];
    returnValue.uv = uv[aVertexIndex];
    return returnValue;
}