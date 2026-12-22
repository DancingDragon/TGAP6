
#ifndef SAMPLERS_HLSLI
#define SAMPLERS_HLSLI

SamplerState TrilinearWrap : register(s0);
SamplerComparisonState ShadowCmpSampler : register(s1);
SamplerState LinearClamp : register(s2);

#endif