#include "../Common.hlsli"
#include "Lighting.hlsli"

Texture2D GBufferAlbedo : register(t20);
Texture2D GBufferNormal : register(t21);
Texture2D GBufferMaterial : register(t22);
Texture2D GBufferEffects : register(t23);
Texture2D GBufferWorldPosition : register(t24);
Texture2D Depth : register(t25);
Texture2D AO : register(t69);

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
    float4 emission = GBufferEffects.Sample(TrilinearWrap, aInput.uv);
    float ssao = AO.Sample(LinearClamp, aInput.uv).r;
    
    float occlusion = material.r;
    float metalness = material.b;
    float roughness = material.g;
    
    const float3 specularColor = lerp((float3) 0.04f, albedo, metalness); //magic .04f
    const float3 diffuseColor = lerp((float3) 0.0f, albedo, 1 - metalness);
    const float3 toView = FB_CameraPos - worldPosition.xyz;
    const float3 toViewDir = normalize(toView);
    
    float3 radiance = 0;
    const int mips = GetNumMips(EnvironmentMap);
    
    // Indirect Diffuse
    const int numMips = mips - 1;
    const float3 iblDiffuse = EnvironmentMap.SampleLevel(TrilinearWrap, worldNormal, numMips).rgb;
    
    // Indirect Specular
    float3 R = reflect(-toViewDir, worldNormal);
    float3 environmentColor = EnvironmentMap.SampleLevel(TrilinearWrap, R, roughness * mips).rgb;
   // float3 environmentColor2 = EnvironmentMap.Sample(TrilinearWrap, R).rgb;
    
    const float NdotV = saturate(dot(worldNormal, toViewDir));
    const float2 brdfLUT = BRDF_LUT_Texture.Sample(LinearClamp, float2(NdotV, roughness)).rg;
    const float3 iblSpecular = environmentColor * (specularColor * brdfLUT.x + brdfLUT.y);
    
    
    const float3 kA = (diffuseColor * iblDiffuse + iblSpecular);
    //const float3 kA = float3(1,1,1);
    radiance += kA;
    radiance *= occlusion;
    radiance *= ssao;
   // radiance += emission;
    return float4(radiance, 1) + emission;
}