#include "../Common.hlsli"
#include "../Materials/MaterialParameters.hlsli"
#include "../Materials/Material.hlsli"

float4 main(VStoPS aPixel) : SV_TARGET
{
    float3 worldNormal = normalize(aPixel.normal);
    float3 worldTangent = normalize(aPixel.tangent);
    float3 worldBinormal = normalize(aPixel.binormal);
    
    
    MaterialPixelParameters params;
    params.pixelColor = aPixel.color;
    params.worldPosition = aPixel.worldPosition;
    params.worldNormal = worldNormal;
    params.worldBinormal = worldBinormal;
    params.worldTangent = worldTangent;
    params.uv0 = aPixel.uv0;
    params.uv1 = aPixel.uv1;
    params.pixelNormal = float3(0,0,1);
    params.metalness = 0;
    params.occlusion = 1;
    params.roughness = 1;
    params.emission = float4(0,0,0,0);
    

    
    MaterialPixel(params);
    
    float3x3 TBN = float3x3(params.worldTangent, params.worldBinormal, params.worldNormal);
    
#ifdef USE_WORLD_NORMAL
    worldNormal = params.worldNormal;
#else
    worldNormal = normalize(mul(params.pixelNormal, TBN));
#endif
    
    
    if (FB_DebugRenderMode == 8)
    {
        params.pixelColor = float4(.5, .5, .5, 1);
    }
    
    return params.pixelColor + params.emission;
}   