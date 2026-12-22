

// if we include vommon we get a shitload of buffers we dont want
cbuffer FrameBuffer : register(b0)
{
    float4x4 FB_WorldToView;
    float4x4 FB_ViewToClip;
    float3 FB_CameraPos;
    float FB_Width;
    float3 FB_CameraDir;
    float FB_Height;
};

struct Vertex
{
    float4 position : POSITION;
    float4 color : COLOR;
};

struct vsOutput
{

    float4 position : SV_Position;
    float4 color : COLOR;
};


vsOutput main( Vertex aVertex )
{
    float4 worldPos = aVertex.position;
    vsOutput result;
    float4 viewPos = mul(FB_WorldToView, worldPos);
    float4 clipPos = mul(FB_ViewToClip, viewPos);
    result.position = clipPos;
    result.color = aVertex.color;
	return result;
}