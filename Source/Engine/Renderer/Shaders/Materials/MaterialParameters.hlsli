#ifndef MATERIAL_PARAMETERS_HLSLI
#define MATERIAL_PARAMETERS_HLSLI


struct   MaterialVertexParameters
{
    float4 worldPosition;
    float4 vertexColor;
    float3 worldNormal;
    float3 worldTangent;
    float3 worldBinormal;
    float2 uv0;
    float2 uv1;
};


struct MaterialPixelParameters
{
    float4 pixelColor;
    float4 worldPosition;
    float3 pixelNormal;
    float3 worldNormal;
    float3 worldBinormal;
    float3 worldTangent;
    float2 uv0;
    float2 uv1;

    float occlusion;
    float roughness;
    float metalness;

    float4 emission;
};

#endif //MATERIAL_PARAMETERS_HLSLI