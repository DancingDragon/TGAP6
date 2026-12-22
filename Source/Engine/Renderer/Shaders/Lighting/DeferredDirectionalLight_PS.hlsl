#include "../Common.hlsli"
#include "Lighting.hlsli"


Texture2D GBufferAlbedo        : register(t20);
Texture2D GBufferNormal        : register(t21);
Texture2D GBufferMaterial      : register(t22);
Texture2D GBufferVertexNormal  : register(t23);
Texture2D GBufferWorldPosition : register(t24);
Texture2D Depth : register(t25);

struct FullscreenVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

float4 main(FullscreenVertex aInput) : SV_TARGET
{
    float4 worldPosition = GBufferWorldPosition.Sample(TrilinearWrap, aInput.uv);
    float3 worldNormal = GBufferNormal.Sample(TrilinearWrap, aInput.uv).xyz;
    float3 material = GBufferMaterial.Sample(TrilinearWrap, aInput.uv).xyz;
    float3 albedo = GBufferAlbedo.Sample(TrilinearWrap, aInput.uv).xyz;
    
    float occlusion = material.r;
    float metalness = material.b;
    float roughness = material.g;
    
    
    //if (FB_)
    
    
    const float3 specularColor = lerp((float3) 0.04f, albedo, metalness); //magic .04f
    const float3 diffuseColor = lerp((float3) 0.0f, albedo, 1 - metalness);
    const float3 toView = FB_CameraPos - worldPosition.xyz;
    const float3 toViewDir = normalize(toView);
    
    int lightIndex = 0;
    
    float depth = Depth.Sample(TrilinearWrap, aInput.uv).r;
    return float4(occlusion * CalculateDirectionalLight(lightIndex, worldPosition, worldNormal, material, toViewDir, diffuseColor, specularColor, depth), 0);

    
}