//PARAM 	//int 	//VALUE

Domain 		?	NONE
		0	Surface
		?	DeferredDecal

Shading		?	NONE
		0	UNLIT
		1	LIT

BlendMode	?	NONE
		0	Opaque
		2	Alpha
		3	Additive

Name 			MaterialName

MaterialShader		Which shader should be used ex. "Textured.hlsli"
			Currently only reads shaders from source/engine/shaders **Will change later to read from stablebin**



Parameters	TYPE	
		0 	float
		1	float4
		2	??
		3	texture2D (path ex. "myCoolTexture_C.dds")
		4+	??
		8	bool

parameters in HLSL is unrealparametername with "MB_"  prefix
textures in HLSL is unrealparametername with "Texture" suffix