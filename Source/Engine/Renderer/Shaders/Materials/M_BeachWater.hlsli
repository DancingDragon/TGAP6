#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D colorTexture : register(t0);
Texture2D normalTexture : register(t1);
Texture2D materialTexture : register(t2);


cbuffer MaterialBuffer : register(b3)
{
    float MB_scrollSpeed;
    float MB_texSizeMeter;
    
    float MB_waveHeight;
    float MB_waveSpeed;
}

void MaterialVertex(inout MaterialVertexParameters vio)
{
    //Tiling on WorldPos
    vio.uv1 = vio.worldPosition.xz * MB_texSizeMeter * 0.001;
    
    //Waves
    float bingus = (1 - vio.uv1.g) * 5; //This is a very bad solution but works now i guess... ¯\_(ツ)_/¯
    vio.worldPosition.y += sin(bingus + (FB_TotalTime * MB_waveSpeed * -7)) * MB_waveHeight;
}

void MaterialPixel(inout MaterialPixelParameters p)
{
    //Scroll UVs
    float2 scrollingUV = float2(p.uv1.r, p.uv1.g + (FB_TotalTime * MB_scrollSpeed));
    
    //Color
    p.pixelColor.rgb = colorTexture.Sample(TrilinearWrap, scrollingUV).rgb;
    
    //Normal map
    float2 normalXY = normalTexture.Sample(TrilinearWrap, scrollingUV).xy;
    normalXY = (normalXY * 2) - 1; // convert from [0, 1] to [-1, 1]
    float normalZ = sqrt(1 - saturate(pow(normalXY.x, 2) + pow(normalXY.y, 2)));
    p.pixelNormal = normalize(float3(normalXY, normalZ));
    
    //Material map
    float3 materialMap = materialTexture.Sample(TrilinearWrap, scrollingUV).xyz;
    p.occlusion = materialMap.x;
    p.roughness = materialMap.y;
    p.metalness = materialMap.z;
    
    //p.pixelColor.rgb = float3(scrollingUV, 0.0);

}