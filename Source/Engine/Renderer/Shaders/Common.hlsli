#ifndef COMMON_HLSLI
#define COMMON_HLSLI

struct VStoPS
{

    float4 position : SV_Position;
    float4 worldPosition : WORLDPOS;
    float4 color : COLOR;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 binormal : BINORMAL;
    float2 uv0 : UV0;
    float2 uv1 : UV1;
};

struct Vertex
{
    float4 position : POSITION;
    float4 color : COLOR;
    uint4 boneIDs : BONEIDS;
    float4 boneWeight : BONEWEIGHTS;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float2 uv0 : UV0;
    float2 uv1 : UV1;
};

cbuffer FrameBuffer : register(b0)
{
    float4x4 FB_WorldToView;
    float4x4 FB_ViewToClip;
    float4x4 FB_InverseView;
    float4x4 FB_InverseProjection;
    float3 FB_CameraPos;
    float FB_Width;
    float3 FB_CameraDir;
    float FB_Height;
    float FB_Near;
    float FB_Far;    
    uint FB_DebugRenderMode;
    float FB_TotalTime;
    float FB_DeltaTime;
    float3 __FB_Padding;
};


cbuffer ObjectBuffer : register(b1)
{
    float4x4 OB_ObjectToWorld;
    float4x4 OB_WorldInvT;
    bool OB_HasBones;
    bool OB_isInstanced;
    uint OB_EntityId;
    bool OB_isSelected; //hade kunnat skicka selected id i FB?
};

cbuffer BoneBuffer : register(b2)
{
    float4x4 BB_BoneTransforms[128];
};


float3 LinearToGamma(float3 aColor)
{
    return pow(abs(aColor), 1.0 / 2.2);
}

int GetNumMips(TextureCube aCube)
{
    int w = 0;
    int h = 0;
    int m = 0;
    aCube.GetDimensions(0, w, h, m);
    return m;
}

float3 GetViewSpacePosition(float2 texcoord, float depth)
{
    float4 clipSpaceLocation;
    clipSpaceLocation.xy = texcoord * 2.0f - 1.0f;
    clipSpaceLocation.y *= -1;
    clipSpaceLocation.z = depth;
    clipSpaceLocation.w = 1.0f;
    float4 homogenousLocation = mul(clipSpaceLocation, FB_InverseProjection);
    return homogenousLocation.xyz / homogenousLocation.w;
}

inline bool IsSaturated(float value)
{
    return value == saturate(value);
}
inline bool IsSaturated(float2 value)
{
    return IsSaturated(value.x) && IsSaturated(value.y);
}

#endif //COMMON_HLSLI