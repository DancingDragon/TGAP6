#include <Engine.pch.h>
#include "Vertex.h"


std::vector<VertexElementDesc> Vertex::GetDescription()
{
	static std::vector<VertexElementDesc> desc{
		{ .semanticName = "POSITION", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32A32_FLOAT },
		{ .semanticName = "COLOR", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32A32_FLOAT },
		{ .semanticName = "BONEIDS", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32A32_UINT },
		{ .semanticName = "BONEWEIGHTS", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32A32_FLOAT },
		{ .semanticName = "NORMAL", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32_FLOAT },
		{ .semanticName = "TANGENT", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32_FLOAT },
		{ .semanticName = "UV", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32_FLOAT },
		{ .semanticName = "UV", .semanticIndex = 1, .format = DXGI_FORMAT_R32G32_FLOAT },
	};
	return desc;
}


std::vector<VertexElementDesc> SimpleVertex::GetDescription()
{
	static std::vector<VertexElementDesc> desc{
		{ .semanticName = "POSITION", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32A32_FLOAT },
		{ .semanticName = "COLOR", .semanticIndex = 0, .format = DXGI_FORMAT_R32G32B32A32_FLOAT }
	};
	return desc;
}


const std::vector<VertexElementDesc> ParticleVertex::GetDescription()
{
	static std::vector<VertexElementDesc> desc{
	{ "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT },
	{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT },
	{ "VELOCITY", 0, DXGI_FORMAT_R32G32B32_FLOAT },
	{ "LIFETIME", 0, DXGI_FORMAT_R32_FLOAT },
	{ "TOTAL_LIFETIME", 0, DXGI_FORMAT_R32_FLOAT },
	{ "ANGLE", 0, DXGI_FORMAT_R32_FLOAT },
	{ "SIZE", 0, DXGI_FORMAT_R32G32_FLOAT },
	{ "CHANNEL_MASK", 0, DXGI_FORMAT_R32G32B32A32_FLOAT }
	};
	return desc;
}