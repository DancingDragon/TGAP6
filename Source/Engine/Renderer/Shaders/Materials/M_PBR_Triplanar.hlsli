#include "MaterialParameters.hlsli"
#include "Common.hlsli"
#include "ShaderUtils/Samplers.hlsli"

Texture2D colorTexture : register(t0);
Texture2D normalTexture : register(t1);
Texture2D materialTexture : register(t2);

Texture2D topColTexture : register(t3);
Texture2D topMatTexture : register(t4);
Texture2D topNormTexture : register(t5);

Texture2D baseNormTexture : register(t6);

#define USE_WORLD_NORMAL

cbuffer MaterialBuffer : register(b3) //Needs to been in sets of 4 channels
{
    //Texture Mapping
    float MB_texSizeMeter;
    float MB_offsetU;
    float MB_offsetV;
    float MB_contrast;
    
    
    //Feature toggles
    bool MB_useDifferentTop;
    bool MB_useBaseNormal;
    float MB_baseNormalAmount;
    bool _Padding;
}


float3 rnmBlendUnpacked(float3 n1, float3 n2)
{
    n1 += float3(0, 0, 1);
    n2 *= float3(-1, -1, 1);
    return n1 * dot(n1, n2) / n1.z - n2;
}

float3 unpackNormal(Texture2D normalmap, float2 uv)
{
    float3 normal;
    normal.xy = normalmap.Sample(TrilinearWrap, uv).xy * 2.0 - 1.0;
    normal.z = sqrt(1 - saturate(pow(normal.x, 2) + pow(normal.y, 2)));
    return normal;
}

void MaterialVertex(inout MaterialVertexParameters vio)
{
    //No vertex shader needed
}
void MaterialPixel(inout MaterialPixelParameters pio)
{    
    //Calc Variables
    float2 UVoffset = float2(MB_offsetU, MB_offsetV);
    float3 worldPosTiled = pio.worldPosition.xyz / (MB_texSizeMeter * 100);
    float3 masks = pow(abs(pio.worldNormal), max(MB_contrast, 0.001));
    masks /= (masks.x + masks.y + masks.z);
    
    //UVs
    float2 uvX = worldPosTiled.zy + UVoffset;
    float2 uvY = worldPosTiled.xz + UVoffset;
    float2 uvZ = worldPosTiled.xy + UVoffset;
    
    //Color
    float3 colorX = colorTexture.Sample(TrilinearWrap, uvX).rgb;
    float3 colorY = float3(1.0, 1.0, 1.0);
    if (MB_useDifferentTop == true)
    {
        colorY = topColTexture.Sample(TrilinearWrap, uvY).rgb;
    }
    if (MB_useDifferentTop == false)
    {
        colorY = colorTexture.Sample(TrilinearWrap, uvY).rgb;
    }
    float3 colorZ = colorTexture.Sample(TrilinearWrap, uvZ).rgb;
    float3 colorBlended = colorX * masks.x + colorY * masks.y + colorZ * masks.z;
    pio.pixelColor.rgb = colorBlended;
    
    //Material
    float3 materialX = materialTexture.Sample(TrilinearWrap, uvX).rgb;
    float3 materialY = float3(1.0, 0.5, 0.0);
    if (MB_useDifferentTop == true)
    {
        materialY = topMatTexture.Sample(TrilinearWrap, uvY).rgb;
    }
    if (MB_useDifferentTop == false)
    {
        materialY = materialTexture.Sample(TrilinearWrap, uvY).rgb;
    }
    float3 materialZ = materialTexture.Sample(TrilinearWrap, uvZ).rgb;
    float3 materialBlended = materialX * masks.x + materialY * masks.y + materialZ * masks.z;
    pio.occlusion = materialBlended.r;
    pio.roughness = materialBlended.g;
    pio.metalness = materialBlended.b;
    
   // Reoriented Normal Mapping blend (https://bgolus.medium.com/normal-mapping-for-a-triplanar-shader-10bf39dca05a)

    // Tangent space normal maps
    float3 tNormalX = unpackNormal(normalTexture, uvX);
    float3 tNormalY = float3(0.0, 0.0, 1.0);
    if (MB_useDifferentTop == true)
    {
        tNormalY = unpackNormal(topNormTexture, uvY);
    }
    if (MB_useDifferentTop == false)
    {
        tNormalY = unpackNormal(normalTexture, uvY);
    }
    float3 tNormalZ = unpackNormal(normalTexture, uvZ);
    // Get absolute value of normal to ensure positive tangent "z" for blend
    float3 absVertNormal = abs(pio.worldNormal);
    // Swizzle world normals to match tangent space and apply RNM blend
    tNormalX = rnmBlendUnpacked(half3(pio.worldNormal.zy, absVertNormal.x), tNormalX);
    tNormalY = rnmBlendUnpacked(half3(pio.worldNormal.xz, absVertNormal.y), tNormalY);
    tNormalZ = rnmBlendUnpacked(half3(pio.worldNormal.xy, absVertNormal.z), tNormalZ);
    // Get the sign (-1 or 1) of the surface normal
    float3 axisSign = sign(pio.worldNormal);
    // Reapply sign to Z
    tNormalX.z *= axisSign.x;
    tNormalY.z *= axisSign.y;
    tNormalZ.z *= axisSign.z;
    // Triblend normals and add to world normal
    float3 outNormal = normalize(
    tNormalX.zyx * masks.x +
    tNormalY.xzy * masks.y +
    tNormalZ.xyz * masks.z );
    //Base Normal
    if (MB_useBaseNormal == true)
    {
        float3 baseNormalTS = unpackNormal(baseNormTexture, pio.uv0);
        float3x3 TBN = float3x3(pio.worldTangent, pio.worldBinormal, pio.worldNormal);
        float3 baseNormalWS = normalize(mul(baseNormalTS, TBN));
        outNormal = normalize(outNormal + (baseNormalWS - pio.worldNormal));
    }
    //Write Final Normal
    
    pio.worldNormal = outNormal;
}