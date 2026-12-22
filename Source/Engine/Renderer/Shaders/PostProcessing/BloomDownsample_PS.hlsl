// Pixel Shader: simple color or texture sample
#include "ShaderUtils/Samplers.hlsli"

Texture2D Texture : register(t0);

struct VSOutput
{
    float4 position : SV_POSITION; // Clip-space position
    float2 uv : TEXCOORD0; // Texture coordinates
};

float4 main(VSOutput input) : SV_TARGET
{
    int2 textureSize;
    int _;
    Texture.GetDimensions(0, textureSize.x, textureSize.y, _);
    
    float2 texelSize = 1.0 / textureSize * 2;
    
    float3 a = Texture.Sample(LinearClamp, float2(input.uv.x - 2 * texelSize.x, input.uv.y + 2 * texelSize.y)).rgb;
    float3 b = Texture.Sample(LinearClamp, float2(input.uv.x, input.uv.y + 2 * texelSize.y)).rgb;
    float3 c = Texture.Sample(LinearClamp, float2(input.uv.x + 2 * texelSize.x, input.uv.y + 2 * texelSize.y)).rgb;
    
    float3 d = Texture.Sample(LinearClamp, float2(input.uv.x - 2 * texelSize.x, input.uv.y)).rgb;
    float3 e = Texture.Sample(LinearClamp, float2(input.uv.x, input.uv.y)).rgb;
    float3 f = Texture.Sample(LinearClamp, float2(input.uv.x + 2 * texelSize.x, input.uv.y)).rgb;
    
    float3 g = Texture.Sample(LinearClamp, float2(input.uv.x - 2 * texelSize.x, input.uv.y - 2 * texelSize.y)).rgb;
    float3 h = Texture.Sample(LinearClamp, float2(input.uv.x, input.uv.y - 2 * texelSize.y)).rgb;
    float3 i = Texture.Sample(LinearClamp, float2(input.uv.x + 2 * texelSize.x, input.uv.y - 2 * texelSize.y)).rgb;
    
    float3 j = Texture.Sample(LinearClamp, float2(input.uv.x - texelSize.x, input.uv.y + texelSize.y)).rgb;
    float3 k = Texture.Sample(LinearClamp, float2(input.uv.x + texelSize.x, input.uv.y + texelSize.y)).rgb;
    float3 l = Texture.Sample(LinearClamp, float2(input.uv.x - texelSize.x, input.uv.y - texelSize.y)).rgb;
    float3 m = Texture.Sample(LinearClamp, float2(input.uv.x + texelSize.x, input.uv.y - texelSize.y)).rgb;
    
    float3 downsample = e * 0.125;
    downsample += (a + c + g + i) * 0.03125;
    downsample += (b + d + f + h) * 0.0625;
    downsample += (j + k + l + m) * 0.125;
    
    return float4(downsample * 0.8, 1);
}