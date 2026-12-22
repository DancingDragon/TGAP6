#include "Common.hlsli"
#include "GBuffer.hlsli"
#include "ShaderUtils/Samplers.hlsli"

Texture2D AlbedoTexture : register(t0);
Texture2D NormalMap : register(t1);
Texture2D MaterialMap : register(t2);


struct VertexToPixel
{
    float4 position : POSITION;
    float4 color : COLOR;
};

GBufferOutput main(VertexToPixel aPixel)
{
    float2 screenRes = float2(1.f / FB_Width, 1.0f / FB_Height);
    float2 texCoord = aPixel.position.xy * screenRes;
    float depth = MaterialMap.Sample(TrilinearWrap, texCoord).x;
    
    
    texCoord = (texCoord - 0.5) * 2.0;
    //texCoord.y *= -1.0;
    float4 posCS = float4(texCoord, depth, 1.0);
    
    float4 posWS = mul(posCS, FB_WorldToView);
    posWS /= posWS.w;
    
    float4 posDS = mul(posWS, OB_WorldInvT);
    
    if (abs(posDS.x) > 1.0 || abs(posDS.y) > 1.0 || abs(posDS.z) > 1.0)
    {
        discard;
    }
    
    float2 uv = (posDS.xy + 1.0) * 0.5;
    uv.y = 1.0 - uv.y;
    
    float4 decalTexVal = AlbedoTexture.Sample(TrilinearWrap, uv);
    
    //clip()
    GBufferOutput result;
    result.albedoTexture = decalTexVal;
    result.materialTexture = float4(0, 0, 0, 0);
    result.normalTexture = float4(0, 0, 0, 0);
    result.emissionTexture = float4(0, 0, 0, 0);
    result.worldPosTexture = float4(0, 0, 0, 0);
    return result;
}