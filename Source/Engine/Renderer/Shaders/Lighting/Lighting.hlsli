#ifndef LIGHTING_HLSLI
#define LIGHTING_HLSLI

#define PI 3.141592f
#define SHADOW_BIAS 0.0f

#include "../ShaderUtils/Samplers.hlsli"

TextureCube EnvironmentMap : register(t98);
Texture2D BRDF_LUT_Texture : register(t99);
Texture2D DirLightShadowMap : register(t100);
Texture2D ShadowMaps[8] : register(t101); // 108
TextureCube ShadowCubeMaps[8] : register(t109); //116? math aint mathing

float SampleShadowMap(uint aIndex, float2 aShadowUV, float aDepth)
{
    switch (aIndex)
    {
        case 0:
            return ShadowMaps[0].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 1:
            return ShadowMaps[1].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 2:
            return ShadowMaps[2].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 3:
            return ShadowMaps[3].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 4:
            return ShadowMaps[4].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 5:
            return ShadowMaps[5].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 6:
            return ShadowMaps[6].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 7:
            return ShadowMaps[7].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        default:
            return 1;

    }
}



float SampleCubeShadowMap(uint aIndex, float3 aShadowUV, float aDepth)
{
    switch (aIndex)
    {
        case 0:
            return ShadowCubeMaps[0].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 1:
            return ShadowCubeMaps[1].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 2:
            return ShadowCubeMaps[2].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 3:
            return ShadowCubeMaps[3].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 4:
            return ShadowCubeMaps[4].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 5:
            return ShadowCubeMaps[5].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 6:
            return ShadowCubeMaps[6].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        case 7:
            return ShadowCubeMaps[7].SampleCmpLevelZero(ShadowCmpSampler, aShadowUV, aDepth);
        default:
            return 1;

    }
}

struct Light
{
    float4x4 viewProjectionTexture;
    
    float3 color;
    float intensity;
    
    float3 position;
    uint type;
    
    float3 direction;
    float radius;
    
    float outerCone;
    float innerCone;
    float2 __padding;
};

cbuffer LightBuffer : register(b4)
{
    Light LB_Lights[8];
    uint LB_NumActiveLights;
    float2 __LB_padding;  //ambient shadow color?
    uint LB_CSM_Count;
    
    float4x4 LB_CSM_LightSpace[4];
    float4 LB_CSM_LightUV[4];
    float4 LB_CSM_Ranges;
};


//float3 ComputeDirectionalLight(in float3 aDirection, in float3 aColor)
//{
//    return float3(0, 0, 0);
//}


float3 Diffuse_BRDF(float3 aDiffuseColor)
{
    return aDiffuseColor / PI;
}

float NormalDistributionFunction_GGX(float aCosTheta, float aAlpha)
{
    float a2 = aAlpha * aAlpha;
    float result = a2 / max((PI * pow(pow(aCosTheta, 2) * (a2 - 1) + 1, 2)), 0.001);
    //if (isnan(result))
    //{
    //    return 0;
    //}
    return result;
}

float3 Fresnel_SphericalGaussianSchlick(float3 aSpecularColor, float aCosTheta)
{
    float p = (-0.55473f * aCosTheta - 6.98316f) * aCosTheta;
    float3 result = aSpecularColor + (1 - aSpecularColor)*pow(2, p);
    return result;
}

float SmithGeometricAttenuationFunction(float3 aNormal, float3 aX, float aK)
{
    float nx = dot(aNormal, aX);
    float demominator = (nx * (1.0f - aK) + aK);
    return nx / demominator;
}

float GeometricAttenuation_Schlick_GGX(float3 aNormal, float3 aLightDirection, float3 aViewDirection, float aRoughness)
{
    float k = pow(aRoughness + 1, 2) / 8;
    return SmithGeometricAttenuationFunction(aNormal, aLightDirection, k) * SmithGeometricAttenuationFunction(aNormal, aViewDirection, k);
}


float3 Specular_BRDF(float3 aSpecularColor, float aRoughness, float3 aNormal, float3 aHalf, float3 aLightDirection, float3 aViewDirection)
{
    //Ks = D(h)*F(v,h)*G(l,v) / 4(n*l)(n*v)
  //  aRoughness = .5;
    float3 result = float3(0, 0, 0);
    float a = pow(aRoughness, 2);
    float cosTheta = dot(aNormal, aHalf);
    float3 T = NormalDistributionFunction_GGX(cosTheta, a) * Fresnel_SphericalGaussianSchlick(aSpecularColor, cosTheta) * GeometricAttenuation_Schlick_GGX(aNormal, aLightDirection, aViewDirection, aRoughness);
    float N = 4 * dot(aNormal, aLightDirection) * dot(aNormal, aViewDirection);
    if (N < 1e-3f)
    {
        return result;
    }
	result = T / N;
    //if (any(isnan(result)))
    //{
    //    return float3(0, 0, 0);
    //}
    return result;
    //return NormalDistributionFunction_GGX(cosTheta, a) * Fresnel_SphericalGaussianSchlick(aSpecularColor, cosTheta);

}


float3 CalculateSpotLight(
    in int aLightIndex,
    in float4 aPixelPosition,
    in float3 aPixelNormal,
    in float3 aMaterial,
    in float3 aToViewDir,
    in float3 aDiffuseColor,
    in float3 aSpecularColor)
{
    float roughness = aMaterial.g;
    
    const float3 toLight = (LB_Lights[aLightIndex].position - aPixelPosition.xyz);
    float distance = max(length(toLight), 0.01);
    const float3 toLightDir = normalize(toLight);
    const float cosInner = cos(LB_Lights[aLightIndex].innerCone); //pre compute these maybe and don do per pixel per object?
    const float cosOuter = cos(LB_Lights[aLightIndex].outerCone); //I get the appeal of depth only passes to save on this bs
    float Fs = dot(-toLightDir, LB_Lights[aLightIndex].direction);
    float Is = smoothstep(cosOuter, cosInner, Fs);
    float alpha = pow(saturate(1.0 - pow(distance / LB_Lights[aLightIndex].radius, 2)), 2) * Is;
    float IL = (LB_Lights[aLightIndex].intensity / (distance * distance)) * alpha;
                
    float shadow = 0;
    const float shadowBias = -0.001f;
    
    const float4 lightSpacePos = mul(LB_Lights[aLightIndex].viewProjectionTexture, aPixelPosition);
    float3 convertedPos = (lightSpacePos.xyz / lightSpacePos.w);
    float2 shadowUV = convertedPos.xy;
    float P = convertedPos.z;
    
    shadow += SampleShadowMap(aLightIndex, shadowUV, P - shadowBias);
                    
    const float3 lightValues = saturate(dot(aPixelNormal, toLightDir)) * LB_Lights[aLightIndex].color * IL * shadow;
            
    const float3 halfAngle = normalize((toLightDir + aToViewDir) / length(toLightDir + aToViewDir));
    const float3 kS = Specular_BRDF(aSpecularColor, roughness, aPixelNormal, halfAngle, toLightDir, aToViewDir);
    float3 kD = Diffuse_BRDF(aDiffuseColor);
    kD *= (1.0f - kS);

    return (kS + kD) * lightValues;
}

float3 CalculateDirectionalLight(
    in int aLightIndex,
    in float4 aPixelPosition,
    in float3 aPixelNormal,
    in float3 aMaterial,
    in float3 aToViewDir,
    in float3 aDiffuseColor,
    in float3 aSpecularColor,
    in float aDepth)
{
    float shadow = 0;
    uint cascadeCount = LB_CSM_Count;
    int layer = -1;
                
    float L[4];
	L[0] = LB_CSM_Ranges.x;
	L[1] = LB_CSM_Ranges.y;
	L[2] = LB_CSM_Ranges.z;
	L[3] = LB_CSM_Ranges.w;

    for (int i = 0; i < (int) cascadeCount; ++i)
    {
        if (aDepth < L[i])
        {
            layer = i;
            break;
        }
    }
    
    if (layer == -1)
    {
        layer = (int) cascadeCount - 1;
    }

    const float4 csmLightSpacePos = mul(LB_CSM_LightSpace[layer], aPixelPosition);
    float3 csmConvertedPos = (csmLightSpacePos.xyz / csmLightSpacePos.w);
        
    float2 csmShadowUV = csmConvertedPos.xy;
    float csmDepth = csmConvertedPos.z;
                
    shadow += SampleShadowMap(aLightIndex, csmShadowUV, csmDepth - SHADOW_BIAS);
    
    const float roughness = aMaterial.g;

    const float3 toLightDir = -LB_Lights[aLightIndex].direction;
    const float3 halfAngle = normalize((toLightDir + aToViewDir) /*/ length(toLightDir + aToViewDir)*/);
    const float3 kS = Specular_BRDF(aSpecularColor, roughness, aPixelNormal, halfAngle, toLightDir, aToViewDir);
    float3 kD = Diffuse_BRDF(aDiffuseColor);

    kD *= (1.0f - kS);
    return (kS + kD) * saturate(dot(aPixelNormal, toLightDir)) * LB_Lights[aLightIndex].color * LB_Lights[aLightIndex].intensity * shadow;
}

float3 CalculatePointLight(
    in int aLightIndex,
    in float4 aPixelPosition,
    in float3 aPixelNormal,
    in float3 aMaterial,
    in float3 aToViewDir,
    in float3 aDiffuseColor,
    in float3 aSpecularColor)
{
    const float3 toPixel = aPixelPosition.xyz - LB_Lights[aLightIndex].position;
  
    float DL = max(length(toPixel), 0.01);
    float alpha = pow(saturate(1.0 - pow(DL / LB_Lights[aLightIndex].radius, 2)), 2);
    float IL = (LB_Lights[aLightIndex].intensity / (DL * DL)) * alpha;
                    
    float shadow = 0;
                
    const float near = 10.0f; //hmm... get fro someware
    const float far = LB_Lights[aLightIndex].radius;
                
    const float3 toLightDir = -normalize(toPixel); //not correct DUDE!?
                
    const float3 toPixelAbs = abs(toPixel);
    const float Z = max(toPixelAbs.x, max(toPixelAbs.y, toPixelAbs.z));
                
    const float fRange = far / (far - near);
    const float v = -fRange * near;
                
    float D = (fRange * Z + v) / Z;
    const float shadowBias = -0.001f;
    D += shadowBias;
                
    shadow += SampleCubeShadowMap(aLightIndex, -toLightDir, D);    
                
    const float3 lightValues = saturate(dot(aPixelNormal, toLightDir)) * LB_Lights[aLightIndex].color * IL * shadow;
    
    float roughness = aMaterial.g;
            
    const float3 halfAngle = normalize((toLightDir + aToViewDir) / length(toLightDir + aToViewDir));
    const float3 kS = Specular_BRDF(aSpecularColor, roughness, aPixelNormal, halfAngle, toLightDir, aToViewDir);
    float3 kD = Diffuse_BRDF(aDiffuseColor);
    kD *= (1.0f - kS);
    return (kS + kD) * lightValues;
}

#endif // LIGHTING_HLSLI