#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D ColorTexture : register(t0);
Texture2D NormalTexture : register(t1);
Texture2D MaterialTexture : register(t2);


cbuffer MaterialBuffer : register(b3)
{
    //Tiling / Offset
    float MB_Tiling;
    float MB_OffsetU;
    float MB_OffsetV;
    
    //Color
    float MB_Exposure;
    float4 MB_Tint;
    
    //Material
    float MB_RoughnessMult;
    float MB_MetallicMult;
}

void MaterialVertex(inout MaterialVertexParameters vin)
{
	// do nothing, just pass through
}
void MaterialPixel(inout MaterialPixelParameters pin)
{
    //UV manip
    float2 UV = (pin.uv0 * MB_Tiling) + float2(MB_OffsetU, MB_OffsetV);
    
    //Color map
    float3 colorMap = ColorTexture.Sample(TrilinearWrap, UV).rgb;
    pin.pixelColor.rgb = (colorMap * MB_Exposure) * MB_Tint.rgb;
    
    //Normal map
    float2 normalXY = NormalTexture.Sample(TrilinearWrap, UV).xy;
    normalXY = (normalXY * 2) - 1; // convert from [0, 1] to [-1, 1]
    float normalZ = sqrt(1 - saturate(pow(normalXY.x, 2) + pow(normalXY.y, 2)));
    pin.pixelNormal = normalize(float3(normalXY, normalZ));
    
    //Material map
    float3 materialMap = MaterialTexture.Sample(TrilinearWrap, UV).xyz;
    pin.occlusion = materialMap.x;
    pin.roughness = materialMap.y * MB_RoughnessMult;
    pin.metalness = materialMap.z * MB_MetallicMult;
}