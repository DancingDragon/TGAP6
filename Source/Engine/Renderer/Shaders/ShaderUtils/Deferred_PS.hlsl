#include "../Common.hlsli"
#include "GBuffer.hlsli"
#include "../Materials/Material.hlsli"
#include "../Materials/MaterialParameters.hlsli"

GBufferOutput main(VStoPS aPixel)
{
    float3 worldNormal = normalize(aPixel.normal);
    float3 worldTangent = normalize(aPixel.tangent);
    float3 worldBinormal = normalize(aPixel.binormal);
    

    
    MaterialPixelParameters params;
    params.pixelColor = aPixel.color;
    params.worldPosition = aPixel.worldPosition;
    params.pixelNormal = float3(0,0,1);
    params.worldNormal = worldNormal;
    params.worldBinormal = worldBinormal;
    params.worldTangent = worldTangent;
    params.metalness = 0;
    params.occlusion = 1;
    params.roughness = 1;
    params.emission = float4(0,0,0,0);
    params.uv0 = aPixel.uv0;
    params.uv1 = aPixel.uv1;
    
    MaterialPixel(params);
    float3x3 TBN = float3x3(params.worldTangent, params.worldBinormal, params.worldNormal);
    
#ifdef USE_WORLD_NORMAL
    worldNormal = params.worldNormal;
#else
    worldNormal = mul(params.pixelNormal, TBN);
#endif

    if (FB_DebugRenderMode == 8)
    {
        params.roughness = 1;
    }

    GBufferOutput result; 
    result.albedoTexture = params.pixelColor;
    result.materialTexture = float4(params.occlusion, params.roughness, params.metalness, 0);
    result.normalTexture = float4(worldNormal, 0);
    result.emissionTexture = params.emission;
    result.worldPosTexture = aPixel.worldPosition;

//#ifdef _DEBUG
    if (FB_DebugRenderMode == 6)
    {
        result.normalTexture = float4((params.pixelNormal + 1) / 2, 1);
    } 
	
//#endif
    return result;
}
