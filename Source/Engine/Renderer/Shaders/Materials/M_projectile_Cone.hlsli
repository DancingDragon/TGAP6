#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D colorTexture : register(t0);

cbuffer MaterialBuffer : register(b3) //Needs to been in sets of 4 channels
{
    //Variables
    float MB_uvSpeedX = float(0.2);
    float MB_uvSpeedY = float(-1.0);
    
    float MB_Brightness = float(3.0);
    
    float _Padding;
}

void MaterialVertex(inout MaterialVertexParameters vio)
{
    //No vertex shader needed
}

void MaterialPixel(inout MaterialPixelParameters pio)
{
    pio.pixelColor = float4(1.0, 1.0, 1.0, 1.0);

    float2 uvSpeed = float2(MB_uvSpeedX, MB_uvSpeedY);
    float2 UV = pio.uv0 + (FB_TotalTime * uvSpeed);
    
    float3 colorSample = colorTexture.Sample(TrilinearWrap, UV).rgb;
    
    pio.pixelColor.rgb = colorSample;
    
    float spirals = saturate((sin(((1 - pio.uv0.x) * 30) + FB_TotalTime * 10) - 0.7) - (colorSample.g * 1.5));
    
    pio.pixelColor.rgb += spirals.rrr;
    pio.pixelColor.rgb *= MB_Brightness.rrr;

}

