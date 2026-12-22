#include "Common.hlsli"

struct VertexInput
{
    float4 position : POSITION;
    float4 color : COLOR;
    uint4 boneIDs : BONEIDS;
    float4 boneWeight : BONEWEIGHTS;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float2 uv0 : UV0;
    float2 uv1 : UV1;
};

VStoPS main(VertexInput input)
{
    VStoPS output;

    float4 localPos = input.position;
    float4 pixelPos = mul(OB_ObjectToWorld, localPos);

    float screenWidth = FB_Width;
    float screenHeight = FB_Height;
    
    float ndcX = (pixelPos.x / screenWidth) * 2.0f - 1.0f;
    float ndcY = 1.0f - (pixelPos.y / screenHeight) * 2.0f;

    output.position = float4(ndcX, ndcY, 0.0f, 1.0f);
    output.color = float4(1.0f, 1.0f, 1.0f, 1.0f);
    output.worldPosition = pixelPos;
    output.uv0 = input.uv0;
    
    output.normal = float3(0, 0, 1);
    output.tangent = float3(1, 0, 0);
    output.binormal = float3(0, 1, 0);
    output.uv1 = float2(0, 0);

    return output;
}