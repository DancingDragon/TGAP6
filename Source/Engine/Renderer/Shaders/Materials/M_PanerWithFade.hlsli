#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D maskTexture : register(t0);

cbuffer MaterialBuffer : register(b3) //Needs to been in sets of 4 channels
{
    //UV Variables
    float MB_uvOffsetX = float(0.0);
    float MB_uvOffsetY = float(0.0);
    float MB_uvSpeedX = float(0.0);
    float MB_uvSpeedY = float(0.0);
    float MB_uvTilingX = float(1.0);
    float MB_uvTilingY = float(1.0);
    
    //Fade Variables
    float MB_startFade = float(1.0);
    float MB_endFade = float(1.0);
    
    //Color and Strength
    float4 MB_mainColor = float4(1.0, 1.0, 1.0, 1.0);
    float4 MB_secondColor = float4(0.0, 0.0, 0.0, 1.0);
    
    float MB_emissionStrength = float(1.0);
    float MB_maskExponent = float(1.0);
    
    bool MB_useGreenChannel = false;
    bool MB_useBlueChannel = false;
    
}

void MaterialVertex(inout MaterialVertexParameters vio)
{
    //No vertex shader needed
}

void MaterialPixel(inout MaterialPixelParameters pio)
{   
    //UVs
    float2 uvOffset = float2(MB_uvOffsetX, MB_uvOffsetY);
    float2 uvSpeed = float2(MB_uvSpeedX, MB_uvSpeedY);
    float2 uvTiling = float2(MB_uvTilingX, MB_uvTilingY);
    
    float2 uvPanning = uvSpeed * FB_TotalTime;
    
    float2 UV = (pio.uv0 + uvOffset + uvPanning) * uvTiling;
    
    //Color
    float3 maskSample = maskTexture.Sample(TrilinearWrap, UV).rgb;
    float mask = maskSample.r;
    if (MB_useGreenChannel == true)
    {
        mask = maskSample.g;
    }
    if (MB_useBlueChannel == true)
    {
        mask = maskSample.b;
    }
    pio.pixelColor.rgb = pow(abs(lerp(MB_secondColor.rgb, MB_mainColor.rgb, mask)), MB_maskExponent) * MB_emissionStrength;
    
    //Alpha Fade
    float endMask = pow(abs(1 - pio.uv0.y), MB_endFade);
    float startMask = saturate(pio.uv0.y * MB_startFade);
    pio.pixelColor.a = startMask * endMask;
    
    //Premult alpha i guess, think prog has a bug with opacity/alpha
    pio.pixelColor.rgb *= pio.pixelColor.aaa;
}

