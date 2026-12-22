#include "MaterialParameters.hlsli"
#include "../Common.hlsli"
#include "../ShaderUtils/Samplers.hlsli"

Texture2D spherePackedTexture : register(t0);
Texture2D swirlTexture : register(t1);


cbuffer MaterialBuffer : register(b3) //Needs to been in sets of 4 channels
{
    float MB_healthNormalized = float(0.47);
    float3 MB_mainColor = float3(0.568, 0.009, 0.009);
}

void MaterialVertex(inout MaterialVertexParameters vio)
{
    //No vertex shader needed
}
void MaterialPixel(inout MaterialPixelParameters pio)
{
    //Rename time cause we're ballers 😎
    float time = FB_TotalTime;
    
    //Parameters
    float gradient =                1 - pio.uv0.y;
    float fresnelSize =             float(0.6); //fresnel reach 0-1 exponetial.
    float3 mainColor = MB_mainColor; //Lerp between main and second to get final color 0-1
    float3 secondaryColor =         float3(0.888, 0.12, 0.12);
    float2 flowSpeed =              float2(1.0, 0.2); //Liquid movement 0->
    float sphereStrength =          float(1.36); // how round it will look 0-5, but be careful since it stretches the swirl texture
    float reflectionConstrast =     float(5.0); // how contrasty the reflection in the ball will be
    
    //Default Fallback Value
    float4 outColor = float4(0.5, 0.5, 0.5, 1.0);
	
	//Read in Textures from spherePacked
    float4 spherePacked = spherePackedTexture.Sample(TrilinearWrap, pio.uv0);
	
	//Distorting UV for liquid
    float2 liquidUV = pio.uv0 + (time * (flowSpeed * 0.1));
    float2 sphereDistort = spherePacked.xy;
    liquidUV += sphereDistort * sphereStrength;
		
	//Color
    float swirl = swirlTexture.Sample(TrilinearWrap, liquidUV).r;
    outColor.rgb = lerp(mainColor, secondaryColor, swirl);
	
	//Remove missing Health
    float healthMask = saturate((MB_healthNormalized - gradient) * 100);
    outColor.rgb *= healthMask;
	
	//creating liquid highight
    float highlightMask = saturate(((MB_healthNormalized - gradient) - 0.01) * 100);
    float highlight = healthMask - highlightMask;
    outColor.rgb = saturate(outColor.rgb + highlight);
	
	//Reflection & Smudge
    float reflection = spherePacked.b;
    reflection = pow(reflection, reflectionConstrast);
    outColor.rgb = saturate(outColor.rgb + reflection);
	
	//Fake Fresel
    float2 uvCentered = pio.uv0 * 2.0 - 1.0;
    float fakeFresnel = length(uvCentered);
    fakeFresnel = pow(fakeFresnel, (.5 + ((1 - fresnelSize) * 25)));
    outColor.rgb = saturate(outColor.rgb + fakeFresnel);
	
	//Adding Alpha and multing color channels
    outColor.a = spherePacked.a;
    outColor.rgb *= outColor.a;
	
    //Output
    pio.pixelColor = outColor;
}