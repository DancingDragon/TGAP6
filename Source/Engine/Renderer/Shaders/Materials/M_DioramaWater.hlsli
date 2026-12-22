#include "MaterialParameters.hlsli"
#include "Common.hlsli"
#include "ShaderUtils/Samplers.hlsli"

Texture2D AlbedoTexture : register(t0);
Texture2D NormalTexture : register(t1);
Texture2D MaterialTexture : register(t2);


cbuffer MaterialBuffer : register(b3)
{
    float MB_speed_x = 0;
    float MB_speed_y = 0;
}

void MaterialVertex(inout MaterialVertexParameters aParameters)
{
    
}

void MaterialPixel(inout MaterialPixelParameters aParameters)
{

    
    float2 new_uv = aParameters.uv0;
    new_uv.x = aParameters.uv0.x + FB_TotalTime * MB_speed_x;
    new_uv.y = aParameters.uv0.y + FB_TotalTime * MB_speed_y;
	
    aParameters.pixelColor = AlbedoTexture.Sample(TrilinearWrap, new_uv);
}