#include "../Common.hlsli"
#include "MaterialParameters.hlsli"

void MaterialVertex(inout MaterialVertexParameters aParameters)
{
    
}

void MaterialPixel(inout MaterialPixelParameters aParameters)
{
    ////Scrolling UVs
    //float speedU = 0.05f; //The value should be gotten from the unreal exporter as it it a material paramater.
    //float speedV = 0.05f; //The value should be gotten from the unreal exporter as it it a material paramater.

    //aParameters.uv0.x = aParameters.uv0.x + (sin(FB_TotalTime / 1) * speedU);
    //aParameters.uv0.y = aParameters.uv0.y + (sin(FB_TotalTime / 1) * speedV);
    //aParameters.pixelColor = AlbedoTexture.Sample(TrilinearWrap, aParameters.uv0);
}