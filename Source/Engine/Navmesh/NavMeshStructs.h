#pragma once
#include <vector>
#include <queue>
#include <Vector.hpp>
#include "NavMeshStructs.h"
#include <Plane.hpp>
namespace CU = CommonUtilities;

struct NavMeshNode
{
	unsigned myNodeIndex = 0;
	std::vector<unsigned> myVertexIndices;
	std::vector<CU::Vector3f> myVertices;
	std::vector<NavMeshNode*> myNeighbors;
	bool myIsActive = true;
	CommonUtilities::Vector3f Center;
	CommonUtilities::Plane<float> Plane;
	CommonUtilities::Vector3f Helpers[3];
};

enum class Status
{
	UnChecked,
	Open,
	Closed
};

struct NodeWeightPair
{
	const NavMeshNode* node = nullptr;
	float weight = float(INT_MAX);

	bool operator<(const NodeWeightPair& other) const
	{
		return weight < other.weight;
	}
};

struct NodeAndPointOutsidePair
{
	const NavMeshNode* node = nullptr;
	CU::Vector3f pointOutside;

	bool operator<(const NodeAndPointOutsidePair& other) const
	{
		return (pointOutside - node->Center).LengthSqr() < (other.pointOutside - other.node->Center).LengthSqr();
	}
};

struct NavmeshNodeData
{
	float weight = float(INT_MAX);
	float g = float(INT_MAX);
	const NavMeshNode* parent = nullptr;
	const NavMeshNode* node = nullptr;
	Status status = Status::UnChecked;
};

struct NavMeshPath
{
	void AddPoint(const CU::Vector3f& aPoint) { myPoints.emplace(aPoint); }
	std::queue<CU::Vector3f> myPoints;
	float myRadius = 25.f;
};

struct Portal
{
	CU::Vector3f myLeft;
	CU::Vector3f myRight;
};

enum class VectorRelation
{
	Left,
	Right,
	Aligned,
};