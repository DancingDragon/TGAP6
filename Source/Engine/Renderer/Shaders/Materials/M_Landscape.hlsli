#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D DirtAlbedoTexture : register(t0);
Texture2D DirtNormalTexture : register(t1);
Texture2D DirtMaterialTexture : register(t2);

Texture2D GrassAlbedoTexture : register(t3);
Texture2D GrassNormalTexture : register(t4);
Texture2D GrassMaterialTexture : register(t5);

Texture2D SandAlbedoTexture : register(t6);
Texture2D SandNormalTexture : register(t7);
Texture2D SandMaterialTexture : register(t8);

Texture2D SplatMapTexture : register(t9);

cbuffer MaterialBuffer : register(b3)
{
    float MB_width = 0;
    float MB_height = 0;
}


void MaterialVertex(inout MaterialVertexParameters aParameters)
{
    
}

struct TextureAttributes
{
    float4 albedo;
    float3 normal;
    float occlusion;
    float roughness;
    float metalness;
    
    void GetAttributes(Texture2D albedoTexture, Texture2D normalTexture, Texture2D materialTexture, float2 UV)
    {
        UV *= 0.125;
        albedo = albedoTexture.Sample(TrilinearWrap, UV);
    
        float2 normalRG = normalTexture.Sample(TrilinearWrap, UV).rg;
        normalRG = (normalRG * 2) - 1;
        float normalB = sqrt(1 - saturate(pow(normalRG.x, 2) + pow(normalRG.y, 2)));
        float3 normalRGB = float3(normalRG, normalB);
        normal = normalize(normalRGB);
    
        const float3 materialMap = materialTexture.Sample(TrilinearWrap, UV).rgb;
        occlusion = materialMap.r;
        roughness = materialMap.g;
        metalness = materialMap.b;
    }
};

void MaterialPixel(inout MaterialPixelParameters aParameters)
{	
    TextureAttributes sand;
    sand.GetAttributes(SandAlbedoTexture, SandNormalTexture, SandMaterialTexture, aParameters.uv0);
    
    TextureAttributes dirt;
    dirt.GetAttributes(DirtAlbedoTexture, DirtNormalTexture, DirtMaterialTexture, aParameters.uv0);
    
    TextureAttributes grass;
    grass.GetAttributes(GrassAlbedoTexture, GrassNormalTexture, GrassMaterialTexture, aParameters.uv0);
    
    
    uint width;
    uint height;
    uint numMips;
    SplatMapTexture.GetDimensions(0, width, height, numMips);
    float2 splatUV;
    
    
    //TODO can i find out how many vertices wide and tall the fbx is?
    splatUV.x = frac(aParameters.uv0.x / MB_width);
    splatUV.y = 1-frac(aParameters.uv0.y / MB_height - 0.008);
    
    float4 splat = SplatMapTexture.Sample(TrilinearWrap, splatUV);
    //TODO: maybe currently conversiontool spits out img1->r img3->g img2->b need to change here to if i change the conversion tool.
    aParameters.pixelColor = splat.r * dirt.albedo + splat.g * grass.albedo + splat.b * sand.albedo;
    aParameters.pixelNormal = normalize(splat.r * dirt.normal + splat.g * grass.normal + splat.b * sand.normal);
    aParameters.metalness = saturate(splat.r * dirt.metalness + splat.g * grass.metalness + splat.b * sand.metalness);
    aParameters.occlusion = saturate(splat.r * dirt.occlusion + splat.g * grass.occlusion + splat.b * sand.occlusion);
    aParameters.roughness = saturate(splat.r * dirt.roughness + splat.g * grass.roughness + splat.b * sand.roughness);
}