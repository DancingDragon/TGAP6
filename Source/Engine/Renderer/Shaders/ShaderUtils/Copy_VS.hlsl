
struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

//generates a fullscreen triangle that covers the quad
VSOutput main(uint vertexID : SV_VertexID)
{
    VSOutput output;

    float2 pos;
    pos.x = (vertexID == 1) ? 3.0 : -1.0;
    pos.y = (vertexID == 2) ? -3.0 : 1.0;
    output.uv = (pos * 0.5f) + 0.5f;
    output.uv.y = -output.uv.y + 1.0f; //down is up otherwise?
    output.position = float4(pos, 0.0, 1.0);
    return output;
}