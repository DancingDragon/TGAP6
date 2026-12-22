#include "MaterialParameters.hlsli"
#include "Common.hlsli"
#include "ShaderUtils/Samplers.hlsli"

Texture2D Sweep : register(t0);

cbuffer MaterialBuffer : register(b3)
{
    float4 MB_Tint = float4(0.0, 0.75, 0.75, 1.0);
    float MB_Speed = 2.0;
    float MB_EdgeWidth = 0.1;
    float MB_EmissiveIntensity = 1.0;
};

void MaterialVertex(inout MaterialVertexParameters vin)
{
    // No vertex deformation for this plane effect.
}

void MaterialPixel(inout MaterialPixelParameters pin)
{
    // Flip U to match the standalone pixel shader.
    float2 uv = float2(1.0 - pin.uv0.x, pin.uv0.y);

    // The red channel stores the grayscale swoosh mask.
    float sweepMask = saturate(Sweep.Sample(TrilinearWrap, uv).r);

    // Looping preview: speed is cycles per second.
    float progress = frac(FB_TotalTime * MB_Speed);

    float edgeWidth = max(MB_EdgeWidth, 0.0001);
    float revealMask = smoothstep(1.0 - progress - edgeWidth, 1.0 - progress, uv.x);

    float alpha = sweepMask * revealMask * MB_Tint.a;

    // Straight-alpha output: alpha controls the texture mask and reveal.
    pin.pixelColor = float4(MB_Tint.rgb, alpha);

    // Keep the PBR material inputs valid for the engine's material pipeline.
    pin.pixelNormal = normalize(pin.worldNormal);
    pin.occlusion = 1.0;
    pin.roughness = 1.0;
    pin.metalness = 0.0;

    // Emissive tint; alpha blending still controls the visible silhouette.
    pin.emission = float4(MB_Tint.rgb * MB_EmissiveIntensity, 0.0);
}
