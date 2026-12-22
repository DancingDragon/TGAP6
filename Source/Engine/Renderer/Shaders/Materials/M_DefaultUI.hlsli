#include "MaterialParameters.hlsli"
#include "../ShaderUtils/Samplers.hlsli"
#include "../Common.hlsli"

Texture2D ElementTexture : register(t0);

void MaterialVertex(inout MaterialVertexParameters aParameters)
{
    
}

void MaterialPixel(inout MaterialPixelParameters aParameters)
{

    aParameters.pixelColor = ElementTexture.Sample(LinearClamp, aParameters.uv0);

}