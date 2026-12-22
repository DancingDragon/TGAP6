#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D AlbedoTexture : register(t0);
Texture2D NormalTexture : register(t1);
Texture2D MaterialTexture : register(t2);


cbuffer MaterialBuffer : register(b3)
{
    float4 MB_Tint = float4(1, 1, 1, 1);
}



void MaterialVertex(inout MaterialVertexParameters vin)
{
	// do nothing, just pass through
}
void MaterialPixel(inout MaterialPixelParameters aParameters)
{
    float4 albedoPixel = AlbedoTexture.Sample(TrilinearWrap, aParameters.uv0);
    aParameters.pixelColor.rgb = albedoPixel.rgb * MB_Tint.rgb;
    //aParameters.pixelColor.rgb = float3(1,0,0);
    aParameters.pixelColor.a = albedoPixel.a * MB_Tint.a;

    float2 normalRG = NormalTexture.Sample(TrilinearWrap, aParameters.uv0).rg;
    normalRG = (normalRG * 2) - 1; // convert from [0, 1] to [-1, 1]

    float normalB = sqrt(1 - saturate(pow(normalRG.x, 2) + pow(normalRG.y, 2)));

    float3 normalRGB = float3(normalRG, normalB);
    aParameters.pixelNormal = normalize(normalRGB);

    const float3 materialMap = MaterialTexture.Sample(TrilinearWrap, aParameters.uv0).rgb;

    aParameters.occlusion = materialMap.r;
    aParameters.roughness = materialMap.g;
    aParameters.metalness = materialMap.b;


}