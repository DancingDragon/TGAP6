// Pick one of these at a time. Keep in mind that ACES and Lottes need to be
// corrected after output but no the Unreal one!

float3 AgxDefaultContrastApprox(float3 x)
{
    const float3 x2 = x * x;
    const float3 x4 = x2 * x2;
 
    return +15.5 * x4 * x2
			- 40.14 * x4 * x
			+ 31.96 * x4
			- 6.868 * x2 * x
			+ 0.4298 * x2
			+ 0.1191 * x
			- 0.00232;
}

float3 Agx(float3 val)
{
    const float3x3 agx_mat = float3x3(
		0.842479062253094, 0.0423282422610123, 0.0423756549057051,
		0.0784335999999992, 0.878468636469772, 0.0784336,
		0.0792237451477643, 0.0791661274605434, 0.879142973793104);

	// DEFAULT_LOG2_MIN      = -10.0
	// DEFAULT_LOG2_MAX      =  +6.5
	// MIDDLE_GRAY           =  0.18
	// log2(pow(2, VALUE) * MIDDLE_GRAY)
	// Adjusted for Unreal's zero exposure compensation
    const float min_ev = -12.47393f; // Default: -12.47393f;
    const float max_ev = 0.526069f; // Default:  4.026069f;

	// Input transform (inset)
    val = mul(val, agx_mat);
  
	// Log2 space encoding
    val = clamp(log2(val), min_ev, max_ev);
    val = (val - min_ev) / (max_ev - min_ev);
  
	// Apply sigmoid function approximation
    val = AgxDefaultContrastApprox(val);

    return val;
}

float3 AgxEotf(float3 val)
{
    const float3x3 agx_mat_inv = float3x3(
		1.19687900512017, -0.0528968517574562, -0.0529716355144438,
		-0.0980208811401368, 1.15190312990417, -0.0980434501171241,
		-0.0990297440797205, -0.0989611768448433, 1.15107367264116);
	
	// Inverse input transform (outset)
    val = mul(val, agx_mat_inv);
  
	// sRGB IEC 61966-2-1 2.2 Exponent Reference EOTF Display
	// NOTE: We're linearizing the output here. Comment/adjust when
	// *not* using a sRGB render target
    val = pow(val, 2.2);

    return val;
}

float3 AgxLook(float3 val)
{
    const float3 lw = float3(0.2126, 0.7152, 0.0722);
    const float luma = dot(val, lw);
  
	// Default
    const float3 offset = float3(0.0, 0.0, 0.0);
    float3 slope = float3(1.0, 1.0, 1.0);
    float3 power = float3(1.0, 1.0, 1.0);
    float sat = 1.0;
 
#if AGX_LOOK == 1
	// Golden
	slope = float3(1.0, 0.9, 0.5);
	power = float3(0.8, 0.8, 0.8);
	sat = 0.8;
#elif AGX_LOOK == 2
	// Punchy
	slope = float3(1.0, 1.0, 1.0);
	power = float3(1.35, 1.35, 1.35);
	sat = 1.4;
#endif
  
	// ASC CDL
    val = pow(val * slope + offset, power);
    return luma + sat * (val - luma);
}

float3 Tonemap_AgX(float3 aColor)
{
    aColor = Agx(aColor);
    aColor = AgxLook(aColor);
    aColor = AgxEotf(aColor);
    return aColor;
}

float3 Tonemap_RealACES(float3 aColor)
{
    static const float3x3 ACESInputMat =
    {
        { 0.59719, 0.35458, 0.04823 },
        { 0.07600, 0.90834, 0.01566 },
        { 0.02840, 0.13383, 0.83777 }
    };

    static const float3x3 ACESOutputMat =
    {
        { 1.60475, -0.53108, -0.07367 },
        { -0.10208, 1.10813, -0.00605 },
        { -0.00327, -0.07276, 1.07602 }
    };
    
    aColor = mul(ACESInputMat, aColor);
    
    float3 a = aColor * (aColor + 0.0245786f) - 0.000090537f;
    float3 b = aColor * (0.983729f * aColor + 0.4329510f) + 0.238081f;
    aColor = a / b;
	
    aColor = mul(ACESOutputMat, aColor);
    
    return saturate(aColor);
}

float3 Tonemap_ACES(float3 aColor)
{
    // Narkowicz 2015, "ACES Filmic Tone Mapping Curve"
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return (aColor * (a * aColor + b)) / (aColor * (c * aColor + d) + e);
}

float3 Tonemap_UnrealEngine(float3 aColor)
{
    // Unreal 3, Documentation: "Color Grading"
	// Adapted to be close to Tonemap_ACES, with similar range
	// Gamma 2.2 correction is baked in, don't use with sRGB conversion!
    return aColor / (aColor + 0.155) * 1.019;
}

float3 Tonemap_Lottes(float3 aColor)
{
	// Lottes 2016, "Advanced Techniques and Optimization of HDR Color Pipelines"
    const float a = 1.6;
    const float d = 0.977;
    const float hdrMax = 8.0;
    const float midIn = 0.18;
    const float midOut = 0.267;

	// Can be precomputed
    const float b =
		(-pow(midIn, a) + pow(hdrMax, a) * midOut) /
		((pow(hdrMax, a * d) - pow(midIn, a * d)) * midOut);
    const float c =
		(pow(hdrMax, a * d) * pow(midIn, a) - pow(hdrMax, a) * pow(midIn, a * d) * midOut) /
		((pow(hdrMax, a * d) - pow(midIn, a * d)) * midOut);

    return pow(aColor, a) / (pow(aColor, a * d) * b + c);
}