#include "ParticleCommon.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"
//#include "Material.hlsli"

Texture2D AlbedoTexture : register(t0);
Texture2D NormalMap : register(t1);
Texture2D MaterialMap : register(t2);
Texture2D FXMap : register(t3);

float4 main(ParticleGStoPS aPixel) : SV_Target
{
    float4 pixelColor = AlbedoTexture.Sample(TrilinearWrap, aPixel.uv);
    float3 material = MaterialMap.Sample(TrilinearWrap, aPixel.uv).rgb;
    //aParameters.occlusion = material.r;
    //aParameters.roughness = material.g;
    //aParameters.metalness = material.b;

    float emission = FXMap.Sample(TrilinearWrap, aPixel.uv).r;
    return float4(1, 1, 1, 1);
    return aPixel.color * pixelColor + pixelColor * emission;
}