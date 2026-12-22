#ifndef PARTICLE_COMMON_HLSLI
#define PARTICLE_COMMON_HLSLI

struct ParticleVertex
{
    float4 position : POSITION;
    float4 color : COLOR;
    float3 velocity : VELOCITY;
    float lifetime : LIFETIME;
    float totalLifetime : TOTAL_LIFETIME;
    float angle : ANGLE;
    float2 size : SIZE;
    float4 channelMask : CHANNEL_MASK;
};

struct ParticleGStoPS
{
    float4 position : SV_Position;
    float4 worldPosition : POSITION;
    float4 color : COLOR;
    float3 velocity : VELOCITY;
    float lifetime : LIFETIME;
    float totalLifetime : TOTAL_LIFETIME;
    float angle : ANGLE;
    float2 size : SIZE;
    float4 channelMask : CHANNEL_MASK;
    float2 uv : UV;
};

#endif