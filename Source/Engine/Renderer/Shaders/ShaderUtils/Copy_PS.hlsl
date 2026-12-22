Texture2D Texture : register(t0);
SamplerState Sampler : register(s0);

struct VSOutput
{
    float4 position : SV_POSITION; 
    float2 uv : TEXCOORD0;
};

float4 main(VSOutput input) : SV_TARGET
{
    float4 output = Texture.Sample(Sampler, input.uv);
    return saturate(output);
}