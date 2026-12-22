#include "../Common.hlsli"
#include "../Materials/MaterialParameters.hlsli"
#include "Lighting.hlsli"
#include "../Materials/Material.hlsli"
//#include "PoissonDisks.hlsli"



float linearize_depth(float d, float zNear, float zFar)
{
    return zNear * zFar / (zFar + d * (zNear - zFar));
}

float4 main(VStoPS aPixel) : SV_TARGET
{
    float3 worldNormal = normalize(aPixel.normal);
    float3 worldTangent = normalize(aPixel.tangent);
    float3 worldBinormal = normalize(aPixel.binormal);
    
    MaterialPixelParameters params;
    params.pixelColor = aPixel.color;
    params.worldPosition = aPixel.worldPosition;
    params.worldNormal = worldNormal;
    params.worldBinormal = worldBinormal;
    params.worldTangent = worldTangent;
    params.uv0 = aPixel.uv0;
    params.uv1 = aPixel.uv1;
    params.pixelNormal = float3(0,0,1);
    params.metalness = 0;
    params.occlusion = 1;
    params.roughness = 1;
    params.emission = float4(0,0,0,0);

    
    MaterialPixel(params);
    
    float3x3 TBN = float3x3(params.worldTangent, params.worldBinormal, params.worldNormal);
    
#ifdef USE_WORLD_NORMAL
    worldNormal = params.worldNormal;
#else
    worldNormal = normalize(mul(params.pixelNormal, TBN));
#endif

    
    float occlusion = params.occlusion;
    float roughness = params.roughness;
    float metalness = params.metalness;

    float3 materialMap = float3(occlusion, roughness, metalness);
    
    if (FB_DebugRenderMode == 8)
    {
        roughness = 1;
        metalness = 0;
        params.pixelColor = float4(.5, .5, .5, 1);
    }


    
    const float3 specularColor = lerp((float3) 0.04f, params.pixelColor.xyz, metalness); //magic .04f
    const float3 diffuseColor = lerp((float3) 0.0f, params.pixelColor.xyz, 1 - metalness);
    const float3 toView = FB_CameraPos - aPixel.worldPosition.xyz;
    const float3 toViewDir = normalize(toView);

    const int mips = GetNumMips(EnvironmentMap);

    // Indirect Diffuse
    const int numMips = mips - 1;
    const float3 iblDiffuse = EnvironmentMap.SampleLevel(TrilinearWrap, worldNormal, numMips).rgb;
    
    // Indirect Specular
    float3 R = reflect(-toViewDir, worldNormal);
    float3 environmentColor = EnvironmentMap.SampleLevel(TrilinearWrap, R, roughness * mips).rgb;
    
    const float NdotV = saturate(dot(worldNormal, toViewDir));
    const float2 brdfLUT = BRDF_LUT_Texture.Sample(LinearClamp, float2(NdotV, roughness)).rg;
    const float3 iblSpecular = environmentColor * (specularColor * brdfLUT.x + brdfLUT.y);
    

    
    float3 radiance = 0;
    for (uint lightIndex = 0; lightIndex < LB_NumActiveLights; lightIndex++)
    {
        switch (LB_Lights[lightIndex].type)
        {
            case 0: //directional
                radiance += CalculateDirectionalLight(lightIndex, aPixel.worldPosition, worldNormal, materialMap, toViewDir, diffuseColor, specularColor, aPixel.position.z);
                break;
            case 1: //Point
                radiance += CalculatePointLight(lightIndex, aPixel.worldPosition, worldNormal, materialMap, toViewDir, diffuseColor, specularColor);
                break;
            case 2: //Spot
                radiance += CalculateSpotLight(lightIndex, aPixel.worldPosition, worldNormal, materialMap, toViewDir, diffuseColor, specularColor);
                break;
            default:
                break;
        }
    }
    
    const float3 kA = (diffuseColor * iblDiffuse + iblSpecular);
    radiance += kA;
    radiance *= occlusion;
    //params.pixelColor = float4(LinearToGamma( /*params.pixelColor.xyz **/radiance), params.pixelColor.a);

    
    //TODO Check this
//#ifdef _DEBUG
    

    switch (FB_DebugRenderMode)
    {
        case 1:
            return params.pixelColor;
        case 2:
            return float4(roughness, roughness, roughness, 1);
        case 3:
            return float4(metalness, metalness, metalness, 1);
        case 4:
            return float4(occlusion, occlusion, occlusion, 1);
        case 6:
            return float4(params.pixelNormal, 1);
        case 7:
            return float4(worldNormal, 1);
        //case 8:
        //    return float4(0.5, 0.5, 0.5, 1);
        default:
            break;
    }

//#endif

    params.pixelColor = float4(radiance, params.pixelColor.a);
   // params.pixelColor = float4(0, 1, 0, 1);
    return params.pixelColor + params.emission;
}
