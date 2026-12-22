#ifndef GBUFFER_HLSLI
#define GBUFFER_HLSLI

struct GBufferOutput
{
    float4 albedoTexture : SV_TARGET0;
    float4 normalTexture : SV_TARGET1;
    float4 materialTexture : SV_TARGET2;
    float4 emissionTexture : SV_TARGET3;
    float4 worldPosTexture : SV_TARGET4;
};


#endif //GBUFFER_HLSLI