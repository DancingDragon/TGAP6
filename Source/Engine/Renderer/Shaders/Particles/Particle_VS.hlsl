#include "ParticleCommon.hlsli"
#include "../Common.hlsli"

ParticleVertex main(ParticleVertex aVertex)
{
    ParticleVertex result = aVertex;
    
    float4 localPos = aVertex.position;
    float4 worldPos = mul(OB_ObjectToWorld, localPos);
    float4 viewPos = mul(FB_WorldToView, worldPos);
    
    result.position = viewPos;
    
    return result;
}