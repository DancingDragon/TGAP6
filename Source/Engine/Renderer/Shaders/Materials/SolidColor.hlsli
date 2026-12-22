#include "MaterialParameters.hlsli"
#include "../Common.hlsli"


#define USE_WORLD_NORMAL

cbuffer MaterialBuffer : register(b3)
{
    float4 MB_Color = float4(1, 1, 1, .5f);
}

void MaterialVertex(inout MaterialVertexParameters aParameters)
{
    
}

void MaterialPixel(inout MaterialPixelParameters aParameters)
{
    aParameters.pixelColor = MB_Color;
}
