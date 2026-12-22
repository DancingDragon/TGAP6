#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

//register texture parameters from engine (with correct naming) + "Texture" suffix
Texture2D opacityTexture : register(t0);


cbuffer MaterialBuffer : register(b3)
{
    //register parameters from engine (with correct naming)
    
    //float4 first, then bools and floats in quartets
    //add padding float, float2, float3 to fill up to four (bool, float, float, padding1   or   float2, padding2   or   bool, padding3)
    
    //float4
    //bool 
    //float3 padding
    //float4
    
    
    float4 MB_black = float4(1.0f, 0.0f, 0.0f, 1.0f); // set default value by equaling to something
    float4 MB_color = float4(1.0f, 0.0f, 0.0f, 1.0f);
    
    float MB_fadeBlackSpeed = float(1.0f);
    float MB_fadeEnd = float(1.0f);
    float MB_fadeOutDelay = float(1.0f);
    float MB_fadeOutSpeed = float(1.0f);
    
    float MB_lifetime = float(0.5f);
    float MB_movementSpeed = float(1.0f);
    float MB_opacityAmount = float(1.0f);
    float MB_exposure = float(1.0f);
    
    float MB_length = float(1.0f);
    float MB_width = float(1.0f);
    float MB_offsetEnd = float(1.0f);
    float MB_offsetStart = float(1.0f);
    
            
}

void MaterialVertex(inout MaterialVertexParameters vin)
{
      
}

void MaterialPixel(inout MaterialPixelParameters pin)
{   
    //emission
    float4 emission = lerp((MB_color * MB_exposure), MB_black, (MB_lifetime * MB_fadeBlackSpeed));
    
    //uv    
    float2 tiling = float2(MB_length, MB_width);
    float2 centerScaledUV = ((pin.uv0 / tiling) + 0.5) - 0.5 / tiling;    
    float2 animatedUV = centerScaledUV + (float2(lerp(MB_offsetStart, MB_offsetEnd, (MB_lifetime * MB_movementSpeed)), 0));      
    
    //opacity
    float opacity = lerp((pow(abs(opacityTexture.Sample(TrilinearWrap, animatedUV).g), MB_opacityAmount)), 0, ((MB_lifetime - MB_fadeOutDelay)) * MB_fadeOutSpeed);
    opacity = saturate(opacity * ((pin.uv0.r * (1 - pin.uv0.r)) * MB_fadeEnd));
    
    if (MB_lifetime == 0)
    {
        opacity = 0;
    }
        
    //output
    //pixel color and emission are ADDED together in unlit mode
    //whether the material is opaque or not, and also lit or not, is linked to the material in UE
    pin.pixelColor = 0;    
    pin.emission = emission;
    pin.emission.a = opacity;       
    
}