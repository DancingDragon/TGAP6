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
	float4 output = Texture.Sample(LinearClamp, input.uv);
    return float4(output.rgb * 0.05, 1);
}