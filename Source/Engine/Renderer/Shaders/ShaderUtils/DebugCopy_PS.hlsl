// Pixel Shader: simple color or texture sample
#include "../Common.hlsli"
#include "Samplers.hlsli"

Texture2D CopyTexture0 : register(t0);
Texture2D CopyTexture1 : register(t1);
Texture2D CopyTexture2 : register(t2);

struct VSOutput
{
    float4 position : SV_POSITION; // Clip-space position
    float2 uv : TEXCOORD0; // Texture coordinates
};
float4 main(VSOutput input) : SV_TARGET
{
    // Example: sample texture
    //return float4(0,0,1,1);

    float4 output = CopyTexture0.Sample(LinearClamp, input.uv);
    [flatten]
    if (FB_DebugRenderMode < 2)
    {
        return saturate(output);
    }

    switch (FB_DebugRenderMode)
    {
        case 2:
            output = float4(output.yyy, 1);
            return saturate(output);
        case 3:
            output = float4(output.zzz, 1);
            return saturate(output);
        case 4:
            output = float4(output.xxx, 1);
            return saturate(output);
        case 6:
            output = float4(output.xy, 0, 1);
            return saturate(output);
        case 7:
            output = (output + 1.f) / 2.f;
            return saturate(output);
        case 8:
            output = float4(output.r, 1.0, 0, 0);
           // output = float4(output.r, 1.0, output.b, 0);
            return saturate(output);

        default:
            return saturate(output);
    }
    
}