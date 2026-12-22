#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

//register texture parameters from engine (with correct naming) + "Texture" suffix

//base textures
Texture2D baseColorTexture : register(t0);
Texture2D baseNormalTexture : register(t1);
Texture2D baseMaterialTexture : register(t2);

//blend1 textures
Texture2D blend1_ColorTexture : register(t3);
Texture2D blend1_NormalTexture : register(t4);
Texture2D blend1_MaterialTexture : register(t5);

//blend2 textures
Texture2D blend2_ColorTexture : register(t6);
Texture2D blend2_NormalTexture : register(t7);
Texture2D blend2_MaterialTexture : register(t8);

//blend texture
Texture2D blendMaskTexture : register(t9);


cbuffer MaterialBuffer : register(b3)
{
    //register parameters from engine (with correct naming)
    
    //float4 first, then bools and floats in quartets
    //add padding float, float2, float3 to fill up to four (bool, float, float, padding1   or   float2, padding2   or   bool, padding3)
    
    //float4
    //bool 
    //float3 padding
    //float4
    
    float4 MB_baseColorTint;
    float4 MB_emissiveColor;
    
    bool MB_useEmissive;
    bool MB_blend1_VertexColorMask;
    bool MB_blend1_UseSecondUVChannel;
    bool MB_useBlend1;
        
    float MB_baseExposure;
    float MB_emissiveIntensity;    
    float MB_blend1_MaskAmount;
    float MB_blend1_TexelDensity;
    
    float MB_blend1_TextureResolution;
    float MB_blend2_MaskAmount;
    float MB_blend2_TexelDensity;
    float MB_blend2_TextureResolution;
    
    bool MB_useBlend2;
    bool MB_blend2_VertexColorMask;
    bool MB_blend2_UseSecondUVChannel;
    float __padding;
            
}

void MaterialVertex(inout MaterialVertexParameters vin)
{
      
}

void MaterialPixel(inout MaterialPixelParameters pin)
{    
    ////base color
    float4 color = baseColorTexture.Sample(TrilinearWrap, pin.uv0);
    color = (color * MB_baseColorTint) * MB_baseExposure;
                    
    //base normal
    float2 baseNormalRG = baseNormalTexture.Sample(TrilinearWrap, pin.uv0).rg;
    baseNormalRG = (baseNormalRG * 2) - 1; // convert from [0, 1] to [-1, 1]
    float baseNormalB = sqrt(1 - saturate(pow(baseNormalRG.x, 2) + pow(baseNormalRG.y, 2)));
    float3 baseNormalRGB = float3(baseNormalRG, baseNormalB);
    baseNormalRGB = normalize(baseNormalRGB);
    
    float3 normal = baseNormalRGB;
    
    //base material
    const float3 baseMaterial = baseMaterialTexture.Sample(TrilinearWrap, pin.uv0).rgb;
    float occlusion = baseMaterial.r;
    float roughness = baseMaterial.g;
    float metalness = baseMaterial.b;
    
    
    float4 emission = 0;
    
    //blend mask + emissive mask
    if (MB_useEmissive == true || MB_useBlend1 == true)
    {
        const float3 blendMask = blendMaskTexture.Sample(TrilinearWrap, pin.uv0).rgb;
                        
        //emissive        
        if (MB_useEmissive == true)
        {
            float emissiveMask = blendMask.r;
            emission = (emissiveMask * MB_emissiveColor) * MB_emissiveIntensity;
        
        }
    
        if (MB_useBlend1 == true)
        {
        //blend1 mask
            float blend1Mask = blendMask.g;
            if (MB_blend1_VertexColorMask == true)
            {
                blend1Mask = pin.pixelColor.g; //pin.pixelColor is both input and output for vertexColor in the pixelshader
            }
        
            blend1Mask = blend1Mask * MB_blend1_MaskAmount;
        
        
        //blend1 uv    
            float2 blend1UV = pin.uv0; //pin is the struct to get material parameters from
            if (MB_blend1_UseSecondUVChannel == true)
            {
                blend1UV = pin.uv1;
            }
            blend1UV = blend1UV * (MB_blend1_TexelDensity / MB_blend1_TextureResolution);
    
        //blend1 color    
            float4 blend1Color = blend1_ColorTexture.Sample(TrilinearWrap, blend1UV);
            color = lerp(color, blend1Color, blend1Mask);                    

        //blend1 normal
            float2 blend1NormalRG = blend1_NormalTexture.Sample(TrilinearWrap, blend1UV).rg;
            blend1NormalRG = (blend1NormalRG * 2) - 1; // convert from [0, 1] to [-1, 1]

            float blend1NormalB = sqrt(1 - saturate(pow(blend1NormalRG.x, 2) + pow(blend1NormalRG.y, 2)));

            float3 blend1NormalRGB = float3(blend1NormalRG, blend1NormalB);
            float3 blend1Normal = normalize(blend1NormalRGB);
        
        //blend angle corrected normal        
            float3 baseNormalBlending = float3(normal.r, normal.g, (normal.b + 1));
         
            float3 blend1NormalBlending = float3((blend1Normal.rg * -1.0), blend1Normal.b);
 
            blend1Normal = normalize((baseNormalBlending * (dot(baseNormalBlending, blend1NormalBlending))) - (normal.b + 1) * blend1NormalBlending);
 
            normal = lerp(normal, blend1Normal, blend1Mask);
                
    
        //blend1 material
            const float3 blend1Material = blend1_MaterialTexture.Sample(TrilinearWrap, blend1UV).rgb;
            occlusion = lerp(occlusion, blend1Material.r, blend1Mask);
            roughness = lerp(roughness, blend1Material.g, blend1Mask);
            metalness = lerp(metalness, blend1Material.b, blend1Mask);
        
        }
            
    
        if (MB_useBlend2 == true)
        {
        //blend2 mask
            float blend2Mask = blendMask.b;
            if (MB_blend2_VertexColorMask == true)
            {
                blend2Mask = pin.pixelColor.b; //pin.pixelColor is both input and output for vertexColor in the pixelshader
            }
        
            blend2Mask = blend2Mask * MB_blend2_MaskAmount;
        
        
        //blend2 uv    
            float2 blend2UV = pin.uv0; //pin is the struct to get material parameters from
            if (MB_blend2_UseSecondUVChannel == true)
            {
                blend2UV = pin.uv1;
            }
            blend2UV = blend2UV * (MB_blend2_TexelDensity / MB_blend2_TextureResolution);
    
        //blend2 color    
            float4 blend2Color = blend2_ColorTexture.Sample(TrilinearWrap, blend2UV);
            color = lerp(color, blend2Color, blend2Mask);
                    
        //blend1 normal
            float2 blend2NormalRG = blend2_NormalTexture.Sample(TrilinearWrap, blend2UV).rg;
            blend2NormalRG = (blend2NormalRG * 2) - 1; // convert from [0, 1] to [-1, 1]

            float blend2NormalB = sqrt(1 - saturate(pow(blend2NormalRG.x, 2) + pow(blend2NormalRG.y, 2)));

            float3 blend2NormalRGB = float3(blend2NormalRG, blend2NormalB);
            float3 blend2Normal = normalize(blend2NormalRGB);
        
        //blend angle corrected normal        
            float3 baseBlend1NormalBlending = float3(normal.r, normal.g, (normal.b + 1));
         
            float3 blend2NormalBlending = float3((blend2Normal.rg * -1.0), blend2Normal.b);
 
            blend2Normal = normalize((baseBlend1NormalBlending * (dot(baseBlend1NormalBlending, blend2NormalBlending))) - (normal.b + 1) * blend2NormalBlending);
 
            normal = lerp(normal, blend2Normal, blend2Mask);
    
        //blend2 material
            const float3 blend2Material = blend2_MaterialTexture.Sample(TrilinearWrap, blend2UV).rgb;
            occlusion = lerp(occlusion, blend2Material.r, blend2Mask);
            roughness = lerp(roughness, blend2Material.g, blend2Mask);
            metalness = lerp(metalness, blend2Material.b, blend2Mask);
        
        }
        
    }
        
    
    
    //output
    pin.pixelColor = color;
    pin.pixelNormal = normal;
    pin.occlusion = occlusion;
    pin.roughness = roughness;
    pin.metalness = metalness;
    pin.emission = emission;
        
}