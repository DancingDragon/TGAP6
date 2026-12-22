// Pixel Shader: simple color or texture sample
Texture2D Texture : register(t0);
//Texture2D Texture1 : register(t1);
SamplerState Sampler : register(s2);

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
    
    //float2 texelSize = 1.0 / textureSize * 2;
    float2 texelSize = 1.0 / float2(1240.0, 720.0); //    textureSize * 2;
    
    float3 a = Texture.Sample(Sampler, float2(input.uv.x - texelSize.x, input.uv.y + texelSize.y)).rgb;
    float3 b = Texture.Sample(Sampler, float2(input.uv.x, input.uv.y + texelSize.y)).rgb;
    float3 c = Texture.Sample(Sampler, float2(input.uv.x + texelSize.x, input.uv.y + texelSize.y)).rgb;
    float3 d = Texture.Sample(Sampler, float2(input.uv.x - texelSize.x, input.uv.y)).rgb;
    float3 e = Texture.Sample(Sampler, float2(input.uv.x, input.uv.y)).rgb;
    float3 f = Texture.Sample(Sampler, float2(input.uv.x + texelSize.x, input.uv.y)).rgb;
    float3 g = Texture.Sample(Sampler, float2(input.uv.x - texelSize.x, input.uv.y - texelSize.y)).rgb;
    float3 h = Texture.Sample(Sampler, float2(input.uv.x, input.uv.y - texelSize.y)).rgb;
    float3 i = Texture.Sample(Sampler, float2(input.uv.x + texelSize.x, input.uv.y - texelSize.y)).rgb;

    float3 upsample = e * 4.0;
    upsample += (b + d + f + h) * 2.0;
    upsample += (a + c + g + i);
    upsample *= 1.0 / 16.0;
    
    return float4(upsample, 1);
}