#pragma once
#include "CommonUtilities/Matrix.hpp"
#include <Vector.hpp>

struct FrameBuffer
{
	CommonUtilities::Matrix4f view;
	CommonUtilities::Matrix4f projection;
	CommonUtilities::Matrix4f inverseView;
	CommonUtilities::Matrix4f inverseProjection;
	CommonUtilities::Vector3f cameraPos;
	float width = 0;
	CommonUtilities::Vector3f cameraDir;
	float height = 0;
	float zNear = 0;
	float zFar = 0;
	uint32_t debugRenderMode = 0;
	float totalTime = 0;
	float deltaTime = 0;
	CommonUtilities::Vector3f __FB_padding;
};

struct ObjectBuffer
{
	CommonUtilities::Matrix4f objectToWorld;
	CommonUtilities::Matrix4f worldInvT;
	unsigned hasBones = 0;
	unsigned isInstanced = 0;
	unsigned entityId = 0;
	unsigned isSelected = 0;
};

struct BoneBuffer
{
	CommonUtilities::Matrix4f bones[128];
};

struct LightData
{
	CommonUtilities::Matrix4f viewProjectionTexture;

	CommonUtilities::Vector3f color;
	float intensity = 0;

	CommonUtilities::Vector3f position;
	unsigned int type = 0;

	CommonUtilities::Vector3f direction;
	float range = 0;

	float outerCone = 0;
	float innerCone = 0;
	CommonUtilities::Vector2f __padding; //use later for the csm?
};

struct LightBuffer
{
	static constexpr unsigned MAX_FORWARD_LIGHTS = 8;

	LightData lights[MAX_FORWARD_LIGHTS];
	unsigned numActiveLights = 0;
	CommonUtilities::Vector2f __padding;
	unsigned numCascades = 0;

	CommonUtilities::Matrix4f lightSpaces[4];
	CommonUtilities::Vector4f uvs[4];
	float ranges[4] = {};
	//Light LB_Lights[8];
	//uint LB_NumActiveLights;
	//float2 __LB_padding;  //ambient shadow color?
	//uint LB_CSM_Count;

	//float4x4 LB_CSM_LightSpace[4];
	//float4 LB_CSM_LightUV[4];
	//float LB_CSM_Ranges[4];
};