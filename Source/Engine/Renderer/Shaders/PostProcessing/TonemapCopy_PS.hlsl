#include "Tonemap.hlsli"


Texture2D Texture : register(t0);
SamplerState Sampler : register(s0);
struct VSOutput
{
    float4 position : SV_POSITION; // Clip-space position
    float2 uv : TEXCOORD0; // Texture coordinates
};
float4 main(VSOutput input) : SV_TARGET
{
    float4 output = Texture.Sample(Sampler, input.uv);
    output = float4(pow(Tonemap_RealACES(output.rgb), 1.0 / 2.2), output.a);
    
    return output;
}