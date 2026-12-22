#include "../Common.hlsli"

struct VertexToPixel
{
    float4 position : POSITION;
    float4 color : COLOR;
};

VertexToPixel main(Vertex aInput)
{
    VertexToPixel output;
    
    float4 worldPos = mul(OB_ObjectToWorld, aInput.position);
    float4 viewPos = mul(FB_WorldToView, worldPos);
    float4 clipPos = mul(FB_ViewToClip, viewPos);
    
    output.position = clipPos;
    output.color = aInput.color;
    return output;
}