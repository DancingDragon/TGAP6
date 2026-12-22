#pragma once

#include <vector>
#include <Renderer/RHI/RHIStructs.h>
#include <CommonUtilities/Vector.hpp>


struct Vertex
{
	CommonUtilities::Vector4f position = { 0,0,0,1 };
	CommonUtilities::Vector4f color = { 1,1,1,1 };
	CommonUtilities::Vector4u boneIDs = { 0,0,0,0 };
	CommonUtilities::Vector4f boneWeights = { 0,0,0,0 };
	CommonUtilities::Vector3f normal = { 0,0,0 };
	CommonUtilities::Vector3f tangent = { 0,0,0 };

	CommonUtilities::Vector2f uv0 = { 0,0 };
	CommonUtilities::Vector2f uv1 = { 0,0 };

	static std::vector<VertexElementDesc> GetDescription();
};


struct SimpleVertex
{
	CommonUtilities::Vector4f position;// = { 0,0,0,1 };
	CommonUtilities::Vector4f color;// = { 1,1,1,1 };
	static std::vector<VertexElementDesc> GetDescription();
};

struct ParticleVertex
{
	CommonUtilities::Vector4f position = { 0,0,0,1 };
	CommonUtilities::Vector4f color = { 1,1,1,1 };
	CommonUtilities::Vector3f velocity = { 0,0,0 };
	float lifeTime = 0;
	float totalLifeTime = 0;
	float angle = 0;
	CommonUtilities::Vector2f size = { 0,0 };
	CommonUtilities::Vector4f channelMask = { 0,0,0,0 };


	static const std::vector<VertexElementDesc> GetDescription();
};