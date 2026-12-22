#include "../Common.hlsli"
#include "../Materials/MaterialParameters.hlsli"
#include "../Materials/Material.hlsli"


StructuredBuffer<float4x4> instanceBuffer : register(t17);

VStoPS main(Vertex aVertex, uint instanceID : SV_InstanceID)
{
    float4 localPos = aVertex.position;
    float3 localNormal = aVertex.normal;
    float3 localTangent = aVertex.tangent;
    
    float4x4 world = OB_ObjectToWorld;
    float4x4 worldInvT = OB_WorldInvT;
    if (OB_isInstanced)
    {
        world = instanceBuffer[instanceID];
        worldInvT = world;

    }
    
    if (OB_HasBones)
    {
        
        float4x4 bone0 = BB_BoneTransforms[aVertex.boneIDs.x] * aVertex.boneWeight.x;
        float4x4 bone1 = BB_BoneTransforms[aVertex.boneIDs.y] * aVertex.boneWeight.y;
        float4x4 bone2 = BB_BoneTransforms[aVertex.boneIDs.z] * aVertex.boneWeight.z;
        float4x4 bone3 = BB_BoneTransforms[aVertex.boneIDs.w] * aVertex.boneWeight.w;
        float4x4 skinMatrix = bone0 + bone1 + bone2 + bone3;
        
        localPos = mul(skinMatrix, localPos); //ordering?
        
        float3x3 skinRotation = (float3x3) skinMatrix;
        localNormal = mul(skinRotation, localNormal);
        localTangent = mul(skinRotation, localTangent);
    }
    
        
    
    float4 worldPos = mul(world, localPos);
    
    float3x3 worldNormalRot = (float3x3) worldInvT;
    float3 worldNormal = normalize(mul(worldNormalRot, localNormal));
    float3 worldTangent = normalize(mul(worldNormalRot, localTangent));
    float3 worldBinormal = normalize(cross(worldNormal, worldTangent)); // cross of 2 normalized should be normalized anyway...
    

    MaterialVertexParameters params;
    params.worldPosition = worldPos;
    params.vertexColor = aVertex.color;
    params.worldNormal = worldNormal;
    params.worldTangent = worldTangent;
    params.worldBinormal = worldBinormal;
    params.uv0 = aVertex.uv0;
    params.uv1 = aVertex.uv1;
    MaterialVertex(params);
    
    
    float4 viewPos = mul(FB_WorldToView, params.worldPosition);
    float4 clipPos = mul(FB_ViewToClip, viewPos);
    
    VStoPS result;
    result.position = clipPos;
    result.color = params.vertexColor;
    result.worldPosition = params.worldPosition;
    result.normal = params.worldNormal;
    result.tangent = params.worldTangent;
    result.binormal = params.worldBinormal;
    result.uv0 = params.uv0;
    result.uv1 = params.uv1;
    return result;
}