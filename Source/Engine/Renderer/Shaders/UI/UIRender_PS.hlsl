#include "Common.hlsli"
#include "Materials/MaterialParameters.hlsli"
#include "Materials/Material.hlsli"
#include "ShaderUtils/Samplers.hlsli"

Texture2D ElementTexture : register(t0);

float4 main(VStoPS aPixel) : SV_TARGET
{

    MaterialPixelParameters parameters = (MaterialPixelParameters) 0;
    parameters.worldPosition = aPixel.worldPosition;
    parameters.pixelColor = aPixel.color;
    parameters.uv0 = aPixel.uv0;

    MaterialPixel(parameters);

    float4 color = ElementTexture.Sample(TrilinearWrap, aPixel.uv0);
   
    if (color.a < 0.01f) 
    {
        discard;
    }

    return color;
}