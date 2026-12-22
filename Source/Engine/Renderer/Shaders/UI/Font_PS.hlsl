#include "Common.hlsli"

Texture2D FontTexture : register(t0);
SamplerState DefaultSampler : register(s0); 

float Median(float r, float g, float b)
{
    return max(min(r, g), min(max(r, g), b));
}

float ScreenPixelRange(float2 uv, uint aWidth, uint aHeight)
{
    float2 unitRange = float2(6, 6) / float2(aWidth, aHeight);
    float2 texSize = float2(1, 1) / fwidth(uv);
    return max(0.5f * dot(unitRange, texSize), 1.0f);
}

float4 main(VStoPS pixel) : SV_TARGET
{
    uint textureWidth, textureHeight, textureMips;
    FontTexture.GetDimensions(0, textureWidth, textureHeight, textureMips);

    float4 texel = FontTexture.Sample(DefaultSampler, pixel.uv0);
    float distance = Median(texel.r, texel.g, texel.b);
    float pxDist = ScreenPixelRange(pixel.uv0, textureWidth, textureHeight);
    float glyphPxDist = pxDist * (distance - 0.5f);

    float opacity = smoothstep(-0.25f, 0.25f, glyphPxDist);

    if (opacity <= 0.01f)
    {       
        discard;
    }
    
    return opacity * pixel.color;
}