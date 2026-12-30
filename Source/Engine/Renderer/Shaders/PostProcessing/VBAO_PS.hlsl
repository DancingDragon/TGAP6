#include "Common.hlsli"
#include "Lighting/Lighting.hlsli"

Texture2D GBufferAlbedo : register(t20);
Texture2D GBufferNormal : register(t21);
Texture2D GBufferMaterial : register(t22);
Texture2D GBufferEffects : register(t23);
Texture2D GBufferWorldPosition : register(t24);
Texture2D Depth : register(t25);

struct FullscreenVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

/* NOTE(leo):
 * Our VBAO implementation is based on Olivier Therrien's
 * modification of Unity's GTAO implementation.
 *
 * Therrien:  https://cdrinmatane.github.io/posts/ssaovb-code/
 * Unity:     https://github.com/Unity-Technologies/Graphics/blob/master/Packages/com.unity.render-pipelines.high-definition/Runtime/Lighting/ScreenSpaceLighting/GTAO.compute
 */

static const int numDirections = 6;
static const uint aoStepCount = 8;
static const float aoStepSize = 250;
static const float aoRadius = 40;
static const float pi = 3.1415926535897932384626;

//float InterleavedGradientNoise(float2 aUV)
//{
//    float3 magic = float3(0.06711056, 0.00583715, 52.9829189);
//    return frac(magic.z * dot(aUV, magic.xy));
//}


float2 GetDirection(float2 aUV, int aDirectionIndex)
{
	// TODO(leo): Implement the noise?

    float rotations[] = { 60.0, 300.0, 180.0, 240.0, 120.0, 0.0, };
    float rotation = rotations[aDirectionIndex] / 360.0;
    //rotation += InterleavedGradientNoise(aUV);
    rotation *= pi;
    return float2(cos(rotation), sin(rotation));
}



float3 GetViewPosition(float2 aUV, float aDepth)
{

    float2 coords = aUV * 2 - 1;
    coords.y *= -1;
    float4 ndcPosition = float4(coords, aDepth, 1);
    float4 viewPosition = mul(FB_InverseProjection, ndcPosition);
    viewPosition.xyz /= viewPosition.w;
    return viewPosition.xyz;
}


float UpdateHorizon(float aMaxHorizon, float aCandidateHorizon, float aDistanceSquared, float aStep)
{
    const float inverseRadiusSquared = 1.0 / (aStep * aStep);
    float falloff = saturate((1.0 - (aDistanceSquared * inverseRadiusSquared)));
    return (aCandidateHorizon > aMaxHorizon)
		? lerp(aMaxHorizon, aCandidateHorizon, falloff)
		: lerp(aMaxHorizon, aCandidateHorizon, 0.03f);
}

float HorizonLoop(
	float3 aViewPosition,
	float3 aViewDirection,
	float2 aRayStart,
	float2 aRayDirection,
	float aRayOffset,
	float aRayStep)
{
    float maxHorizon = -1;
    float t = aRayOffset * aRayStep + aRayStep;

    
    float o = 1.0 / float(aoStepCount);
    for (uint i = 0; i < aoStepCount; i++)
    {
        o += o;
        float oo = o * o;
        //o *= o * o;
		// TODO(leo): Remove hardcoded resolution probably
        float2 samplePosition = max(2, min(aRayStart + oo * aRayDirection * aRayStep, float2(FB_Width - 2, FB_Height - 2)));

		// TODO(leo): Implement Unity's mipmap stuff here? Not sure how necessary it is.
        float sampleDepth = Depth.Sample(TrilinearWrap, samplePosition / float2(FB_Width, FB_Height)).r;
        float3 sampleViewPos = GetViewPosition(samplePosition / float2(FB_Width, FB_Height), sampleDepth);

        float3 deltaPosition = sampleViewPos - aViewPosition;
        float deltaLengthSquared = dot(deltaPosition, deltaPosition);

        float currentHorizon = dot(deltaPosition, aViewDirection) * rsqrt(deltaLengthSquared);
        maxHorizon = UpdateHorizon(maxHorizon, currentHorizon, deltaLengthSquared, aRayStep);

        t += aRayStep;
        //aRayStep *= 1.15;
    }

    return maxHorizon;
}

float IntegrateArcUniform(float aHorizon1, float aHorizon2)
{
    return (1.0 - cos(aHorizon1) + (1.0 - cos(aHorizon2)));
}

float IntegrateArcCosWeighted(float aHorizon1, float aHorizon2, float aN, float aCosN)
{
    aHorizon1 *= 2;
    aHorizon2 *= 2;
    float sinN = sin(aN);
    return 0.25 * ((-cos(aHorizon1 - aN) + aCosN + aHorizon1 * sinN) + (-cos(aHorizon2 - aN) + aCosN + aHorizon2 * sinN));
}

float4 main(FullscreenVertex aInput) : SV_TARGET
{
    float4 worldPosition = GBufferWorldPosition.Sample(TrilinearWrap, aInput.uv);
    float depth = Depth.Sample(TrilinearWrap, aInput.uv).r;
    float3 viewPosition = GetViewPosition(aInput.uv, depth);
    float3 viewDirection = normalize(-viewPosition.xyz);
    float3 worldNormal = GBufferNormal.Sample(TrilinearWrap, aInput.uv).xyz;
    float3 viewNormal = mul(FB_WorldToView, float4(worldNormal, 0)).xyz;

    int3 textureSize;
    GBufferWorldPosition.GetDimensions(0, textureSize.x, textureSize.y, textureSize.z);
    int2 pixelPosition = aInput.uv * textureSize.xy;
    float offset = 0.25 * ((pixelPosition.y - pixelPosition.x) & 0x3); // what?
    offset = frac(offset);

    float2 aspect = float2(FB_Width, FB_Height) / FB_Width;
    float step = ((aoRadius * FB_ViewToClip._11) / viewPosition.z);
    //step = (aoRadius / viewPosition.z);
    step = aoRadius;

    float2 rayStart = aInput.uv * textureSize.xy;

    float integral = 0;

    float2 avgHorizon = 0;

    for (int i = 0; i < numDirections; i++)
    {
        float2 direction = GetDirection(aInput.uv, i);
        float3 sliceNormal = normalize(cross(float3(direction, 0), viewDirection));
        direction.y *= -1;
  
        float3 projectedNormal = viewNormal - sliceNormal * dot(viewNormal, sliceNormal);
        float projectedLength = length(projectedNormal);
        float cosProjected = dot(projectedNormal / projectedLength, viewDirection);

        float3 sliceTangent = cross(viewDirection, sliceNormal);
        float deltaAngle = -sign(dot(projectedNormal, sliceTangent)) * acos(cosProjected);

        //offset = 0;
        float2 maxHorizons;
        maxHorizons.x = HorizonLoop(viewPosition.xyz, viewDirection, rayStart, direction.xy * aspect, offset, step);
        maxHorizons.y = HorizonLoop(viewPosition.xyz, viewDirection, rayStart, -direction.xy * aspect, offset, step);

        avgHorizon += maxHorizons;

        maxHorizons.x = -acos(maxHorizons.x);
        maxHorizons.y = acos(maxHorizons.y);

        maxHorizons.x = deltaAngle + max(maxHorizons.x - deltaAngle, -pi / 2.0);
        maxHorizons.y = deltaAngle + min(maxHorizons.y - deltaAngle, pi / 2.0);
        
        integral += (any(isnan(maxHorizons)) || isnan(deltaAngle))
			? 1.0
		//	: IntegrateArcUniform(maxHorizons.x, maxHorizons.y);
			: IntegrateArcCosWeighted(maxHorizons.x, maxHorizons.y, deltaAngle, cosProjected);
    }

    integral /= numDirections;

    avgHorizon /= numDirections;

	//return float4(avgHorizon.rg, 0, 1);
    return float4(integral.rrr, 1);
}