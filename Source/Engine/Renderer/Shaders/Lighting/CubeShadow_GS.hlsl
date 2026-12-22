#include "../Common.hlsli"
#include "Lighting.hlsli"

static const float4x4 cubeViews[6] =
{//X+
    float4x4(
    0, 0,-1, 0,
    0, 1, 0, 0,
    1, 0, 0, 0,
    0, 0, 0, 1),
    //X-
        float4x4(
    0, 0, 1, 0,
    0, 1, 0, 0,
   -1, 0, 0, 0,
    0, 0, 0, 1),
    //Y+
        float4x4(
    1, 0, 0, 0,
    0, 0,-1, 0,
    0, 1, 0, 0,
    0, 0, 0, 1),
    //Y-
            float4x4(
    1, 0, 0, 0,
    0, 0, 1, 0,
    0,-1, 0, 0,
    0, 0, 0, 1),
    //Z+
    float4x4(
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 1, 0,
    0, 0, 0, 1),
    //Z-
    float4x4(
    -1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0,-1, 0,
    0, 0, 0, 1),
};

struct GSOutput
{
	float4 position : SV_POSITION;
    uint face : SV_RenderTargetArrayIndex;
};


[maxvertexcount(18)]
void main(
	triangle VStoPS input[3], 
	inout TriangleStream< GSOutput > output
)
{
    for (uint f = 0; f < 6; ++f)
    {
        
        for (uint i = 0; i < 3; i++)
        {
            GSOutput vertex;
            float3 posRelativeToLight = input[i].worldPosition.xyz - FB_CameraPos;
            float4 viewSpacePos = mul(cubeViews[f], float4(posRelativeToLight, 1.0f));
           // float4 viewSpacePos = float4(posRelativeToLight, 1.0f);
            //float4 viewSpacePos = mul(cubeViews[f], input[i].position);
            vertex.position = mul(FB_ViewToClip, viewSpacePos);
            //viewSpacePos = normalize(viewSpacePos);
           // vertex.position = input[i].position;
                

          //  viewSpacePos.z = linearize_depth(viewSpacePos.z, 10, LB_Lights[LB_NumActiveLights].radius);
           // vertex.position = viewSpacePos;
            vertex.face = f;
            output.Append(vertex);
        }
        output.RestartStrip();
    }
}