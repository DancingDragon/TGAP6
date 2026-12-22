#pragma once
#include <Scene/Component.h>
#include <Vector.hpp>
#include "NavMeshStructs.h"
#include <queue>
#include <ThirdParty/TGAFBX/TGAFbx.h>

namespace CommonUtilities
{
	template<typename T>
	class Ray;
}

struct PathFollowingData;

struct PathFollowingInData
{
	CommonUtilities::Vector3f position;
	NavMeshNode** nodeHint;
};

class NavMesh
{
public:
    bool Load(const std::string& aFBXPath);
    bool LoadFromTGAFBX(const std::shared_ptr<TGA::FBX::NavMesh>& aNavMeshFBX);

	void DebugRender();

	void CreatePathInternal(PathFollowingData& outData, const NavMeshNode* aStartNode, const NavMeshNode* anEndNode, const CommonUtilities::Vector3f& aStartPos, const CommonUtilities::Vector3f& anEndpos) const;
	void CreatePath(PathFollowingData& outData, const PathFollowingInData& aStartPosition, const CU::Ray<float>& aRay) const;
	void CreatePath(PathFollowingData& outData, const PathFollowingInData& aStartPosition, const PathFollowingInData& aEndPosition) const;

	void PerformFunnelling(PathFollowingData& outData, const CU::Vector3f& aStartPosition, const CU::Vector3f& aEndPosition, const std::vector<const NavMeshNode*>& aNodeList) const;

	const NavMeshNode* GetNodeFromRay(const CU::Ray<float>& aRay, CU::Vector3f& outIntersectionPoint, NavMeshNode** inoutLastTraveledNode = nullptr) const;
	const NavMeshNode* GetNodeFromPosition(const CU::Vector3f& aPosition, NavMeshNode** inoutLastTraveledNode = nullptr) const;
	bool IsPointOnNode(const NavMeshNode& aNode, const CU::Vector3f& aPosition) const;
	CU::Vector3f GetClosestPointOnNode(const NavMeshNode& aNode, const CU::Vector3f& aPointOutsideNode) const;

	unsigned int GetNodeCount() const { return static_cast<unsigned>(myNodes.size()); }

	void RemoveNotConnectedIslands(const NavMeshNode* aStartNode);

	bool drawNavMesh = false;
private:
	const NavMeshNode* GetNodeFromRayInternal(const CU::Ray<float>& aRay, CU::Vector3f& outIntersectionPoint) const;
	void SetConnections();
	Portal GetPortalBetweenNodes(const NavMeshNode* aFromNode, const NavMeshNode* aToNode) const;
	VectorRelation GetVectorRelation(const CU::Vector3f& aForward, const CU::Vector3f& aVector) const;

    std::vector<NavMeshNode> myNodes;
	
};

