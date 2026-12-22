#include "LUTFunctions.hlsli"

struct FullTextureVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

float4 main(FullTextureVertex aVertex) : SV_TARGET
{
    
    float2 things = IntegrateBRDF(aVertex.uv.x, aVertex.uv.y);
    
    return float4(things, 1.0f, 1.0f);
}