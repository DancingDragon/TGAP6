#include "ParticleCommon.hlsli"
#include "../Common.hlsli"

[maxvertexcount(4)]
void main(point ParticleVertex aInput[1], inout TriangleStream<ParticleGStoPS> output)
{
    const float2 offsets[4] =
    {
        { -1, 1 },
        { 1, 1 },
        { -1, -1 },
        { 1, -1 }
    };
    
    const float2 uvs[4] =
    {
        { 0, 0 },
        { 1, 0 },
        { 0, 1 },
        { 1, 1 }
    };
    
    ParticleVertex vertex = aInput[0];
    for (int i = 0; i < 4; ++i)
    {
        ParticleGStoPS result;
        result.position = vertex.position;
        result.position.xy += offsets[i] * vertex.size;
        result.uv = uvs[i];
        result.angle = vertex.angle;
        result.channelMask = vertex.channelMask;
        result.color = vertex.color;
        result.lifetime = vertex.lifetime;
        result.totalLifetime = vertex.totalLifetime;
        result.velocity = vertex.velocity;
        
        float s = sin(vertex.angle);
        float c = cos(vertex.angle);
        float2x2 rotationMatrix = float2x2(c, -s, s, c);
        result.position.xy = vertex.position.xy + mul(rotationMatrix, result.position.xy - vertex.position.xy);
        
        
        result.worldPosition = mul(FB_InverseView, result.position); //ouch
        result.position = mul(FB_ViewToClip, result.position);
        
        
        result.size = vertex.size;
        output.Append(result);
    }
}