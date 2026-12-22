#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"


Texture2D flipbookHeightTextureTexture : register(t0);


cbuffer MaterialBuffer : register(b3)
{
    float4 MB_color;
    float MB_heightIntensity;
    float MB_framesX;
    float MB_framesY;
    float MB_framesPerSecond;
}

void MaterialVertex(inout MaterialVertexParameters vin)
{
    float time = FB_TotalTime;
    
    
    //Import UV
    float2 flipbookUV = vin.uv0;
	
	//Calc Step Size
    float2 stepsize = 1.0 / float2(MB_framesX, MB_framesY);
	
	//Zoom in to first frame
    flipbookUV *= stepsize;
	flipbookUV.y += (1.0 - stepsize.y);
	
	//Calculate frame number
    int frame = time * MB_framesPerSecond;
	
	//offset U
    flipbookUV.x += (stepsize.x * frame);
	
	//offset V
    flipbookUV.y += floor(frame / (MB_framesX)) * stepsize.y;
    
	//Output
    float flipBookTexture = flipbookHeightTextureTexture.SampleLevel(TrilinearWrap, flipbookUV, 0).x;
    vin.uv1 = flipbookUV;
    vin.worldPosition.y += (flipBookTexture - 0.5) * MB_heightIntensity;
}

void MaterialPixel(inout MaterialPixelParameters pin)
{
    pin.pixelColor = MB_color;
    float flipBookTexture = flipbookHeightTextureTexture.Sample(TrilinearWrap, pin.uv1).r;
    pin.pixelColor.rgb *= flipBookTexture.rrr;
}