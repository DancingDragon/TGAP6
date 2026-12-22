#include "Engine.pch.h"
#include "NavMesh.h"
#include <ThirdParty/TGAFBX/Importer.h>
#include <Vector.hpp>
#include <Engine.h>
#include <Config/Config.h>
#include <Intersection.hpp>
#include "NavMesh_AStar.hpp"
#include <Scene/Entity.h>
#include <Renderer/Renderer.h>
#include <DebugConsole/DebugConsole.h>

#include "Components/Actor/NavmeshActor.h"

bool NavMesh::Load(const std::string& aFBXPath)
{
	myNodes.clear();

	Engine::debugConsole->BindVariable<bool>("draw_navmesh", &drawNavMesh);

	std::shared_ptr<TGA::FBX::NavMesh> navMeshFbx = std::make_shared<TGA::FBX::NavMesh>();
	const std::string navMeshPath = Config::ResolveDataPath(aFBXPath).string();

	constexpr bool shouldTriangulate = true;
	TGA::FBX::FbxImportStatus result = TGA::FBX::Importer::LoadNavMesh(navMeshPath, *navMeshFbx, shouldTriangulate);

	if (result.Result == TGA::FBX::FbxImportResult::Success || result.Result == TGA::FBX::FbxImportResult::SuccessWithWarnings)
	{
		if (LoadFromTGAFBX(navMeshFbx))
		{
			return true;
		}
	}
	return false;
}

bool NavMesh::LoadFromTGAFBX(const std::shared_ptr<TGA::FBX::NavMesh>& aNavMeshFBX)
{
	if (aNavMeshFBX->Chunks.size() != 1)
	{
		return false;
	}

	const TGA::FBX::NavMesh::NavMeshChunk& chunk = aNavMeshFBX->Chunks[0];

	Transform rotation;
	rotation.Rotate({ 0, 180.f * Mathf::DegToRad, 0 });
	rotation.Rotate({ 90.f * Mathf::DegToRad, 0, 0 });
	CU::Matrix4f rotationInv = rotation.GetAsMatrix().GetFastInverse();

	for (const TGA::FBX::NavMesh::NavMeshPolygon& polygon : chunk.Polygons)
	{
		if (polygon.Indices.size() != 3)
		{
			return false;
		}

		NavMeshNode node;
		for (unsigned vertexIndex : polygon.Indices)
		{
			node.myVertexIndices.push_back(vertexIndex);

			CU::Vector4f rotatedPosition = { chunk.Vertices[vertexIndex].Position[1], chunk.Vertices[vertexIndex].Position[2], chunk.Vertices[vertexIndex].Position[0], 1 };
			rotatedPosition = rotatedPosition * rotationInv;

			CU::Vector3f vertex;
			vertex.x = rotatedPosition.x;
			vertex.y = -rotatedPosition.y;
			vertex.z = rotatedPosition.z;

			node.myVertices.push_back(vertex);
			node.Center += vertex;
		}

		node.Center /= static_cast<float>(node.myVertices.size());

		node.Plane = CommonUtilities::Plane<float>(node.myVertices[0], node.myVertices[1], node.myVertices[2]);
		node.myNodeIndex = static_cast<unsigned>(myNodes.size());
		myNodes.push_back(node);
	}

	SetConnections();

	return true;
}

void NavMesh::DebugRender()
{
	if (!drawNavMesh)
	{
		return;
	}

#ifdef _DEBUG
	for (const NavMeshNode& node : myNodes)
	{
		CommonUtilities::Vector4f color = { 1,1,1,1 };
		if (!node.myIsActive)
			color = { 1,0,0,1 };
		Engine::renderer->DrawLine(node.myVertices[0], node.myVertices[1], color);
		Engine::renderer->DrawLine(node.myVertices[1], node.myVertices[2], color);
		Engine::renderer->DrawLine(node.myVertices[2], node.myVertices[0], color);
	}
#endif
}

void NavMesh::CreatePathInternal(PathFollowingData& outData, const NavMeshNode* aStartNode, const NavMeshNode* anEndNode, const CommonUtilities::Vector3f& aStartPos, const CommonUtilities::Vector3f& anEndpos) const
{
	if (aStartNode == nullptr || anEndNode == nullptr)
	{
		return;
	}

	outData.Path.clear();
	std::vector<const NavMeshNode*> nodeList = NavMesh_AStar(myNodes, aStartNode->myNodeIndex, anEndNode->myNodeIndex);


	if (nodeList.size() > 0)
	{
		PerformFunnelling(outData, aStartPos, anEndpos, nodeList);

		if (outData.Path.size() > 1)
		{
			outData.CurrentSegmentStartPos = outData.Path[0];
			outData.CurrentSegmentEndPos = outData.Path[1];
			outData.ReachedEnd = false;
			outData.CurrentIndex = 1;
		}
	}
}

void NavMesh::CreatePath(PathFollowingData& outData, const PathFollowingInData& aStartPosition, const CU::Ray<float>& aRay) const
{
	const NavMeshNode* startNode = GetNodeFromPosition(aStartPosition.position, aStartPosition.nodeHint);
	CU::Vector3f endPos;
	const NavMeshNode* endNode = GetNodeFromRay(aRay, endPos);

	CreatePathInternal(outData, startNode, endNode, aStartPosition.position, endPos);
}

void NavMesh::CreatePath(PathFollowingData& outData, const PathFollowingInData& aStartPosition, const PathFollowingInData& aEndPosition) const
{
	const NavMeshNode* startNode = GetNodeFromPosition(aStartPosition.position, aStartPosition.nodeHint);
	const NavMeshNode* endNode = GetNodeFromPosition(aEndPosition.position, aEndPosition.nodeHint);
	CreatePathInternal(outData, startNode, endNode, aStartPosition.position, aEndPosition.position);
}

void NavMesh::PerformFunnelling(PathFollowingData& outData, const CU::Vector3f& aStartPosition, const CU::Vector3f& aEndPosition, const std::vector<const NavMeshNode*>& aNodeList) const
{
	const NavMeshNode* startNode = aNodeList.front();
	const NavMeshNode* endNode = aNodeList.back();

	if (startNode->myNodeIndex == endNode->myNodeIndex)
	{
		outData.Path.push_back(aStartPosition);
		outData.Path.push_back(aEndPosition);
		return;
	}

	const unsigned nrOfNodes = static_cast<unsigned>(aNodeList.size());

	std::vector<Portal> portals;
	portals.reserve(nrOfNodes - 1);

	for (unsigned i = 0; i < nrOfNodes - 1; i++)
	{
		const Portal portal = GetPortalBetweenNodes(aNodeList[i], aNodeList[i + 1]);
		portals.push_back(portal);
	}

	portals.push_back({ aEndPosition, aEndPosition });

	outData.Path.push_back(aStartPosition);
	CU::Vector3f apex = aStartPosition;
	unsigned leftIndex = 0;
	unsigned rightIndex = 0;

	const unsigned nrOfPortals = static_cast<unsigned>(portals.size());
	for (unsigned i = 1; i < nrOfPortals; i++)
	{
		if (portals[i].myLeft != portals[leftIndex].myLeft)
		{
			const CU::Vector3f newSide = portals[i].myLeft - apex;
			const CU::Vector3f oldSide = portals[leftIndex].myLeft - apex;
			const bool makesFunnelWider = GetVectorRelation(oldSide, newSide) == VectorRelation::Left;
			if (!makesFunnelWider)
			{
				const CU::Vector3f rightSide = portals[rightIndex].myRight - apex;
				const bool crossesOtherSide = GetVectorRelation(rightSide, newSide) == VectorRelation::Right;
				if (crossesOtherSide)
				{
					outData.Path.push_back(portals[rightIndex].myRight);
					apex = portals[rightIndex].myRight;

					// Find next portal where the right side is not our new apex.
					bool newPortalFound = false;
					for (unsigned j = rightIndex + 1; j < nrOfPortals; j++)
					{
						if (portals[j].myRight != apex)
						{
							leftIndex = j;
							rightIndex = j;
							i = j;
							newPortalFound = true;
							break;
						}
					}

					if (!newPortalFound)
					{
						// If we run out of portals then we can go straight to the end.
						break;
					}
				}
				else
				{
					leftIndex = i;
				}
			}
		}

		if (portals[i].myRight != portals[rightIndex].myRight)
		{
			const CU::Vector3f newSide = portals[i].myRight - apex;
			const CU::Vector3f oldSide = portals[rightIndex].myRight - apex;
			const bool makesFunnelWider = GetVectorRelation(oldSide, newSide) == VectorRelation::Right;
			if (!makesFunnelWider)
			{
				const CU::Vector3f leftSide = portals[leftIndex].myLeft - apex;
				const bool crossesOtherSide = GetVectorRelation(leftSide, newSide) == VectorRelation::Left;
				if (crossesOtherSide)
				{
					outData.Path.push_back(portals[leftIndex].myLeft);
					apex = portals[leftIndex].myLeft;

					// Find next portal where the left side is not our new apex.
					bool newPortalFound = false;
					for (unsigned j = leftIndex + 1; j < nrOfPortals; j++)
					{
						if (portals[j].myLeft != apex)
						{
							leftIndex = j;
							rightIndex = j;
							i = j;
							newPortalFound = true;
							break;
						}
					}

					if (!newPortalFound)
					{
						// If we run out of portals then we can go straight to the end.
						break;
					}
				}
				else
				{
					rightIndex = i;
				}
			}
		}
	}

	outData.Path.push_back(aEndPosition);
}

const NavMeshNode* NavMesh::GetNodeFromRayInternal(const CU::Ray<float>& aRay, CU::Vector3f& outIntersectionPoint) const
{
	const NavMeshNode* closestNode = nullptr;
	float worldRecord = std::numeric_limits<float>::max();
	CommonUtilities::Vector3f nodeIntersectionPoint;

	for (const NavMeshNode& node : myNodes)
	{
		if (!node.myIsActive)
			continue;


		CU::Vector3f intersectionPoint;
		if (CU::IntersectionPlaneRay(node.Plane, aRay, intersectionPoint))
		{
			if (IsPointOnNode(node, intersectionPoint))
			{
				outIntersectionPoint = intersectionPoint;
				return &node;
			}
			else
			{
				float dist = (intersectionPoint - node.Center).LengthSqr();
				if (dist < worldRecord)
				{
					worldRecord = dist;
					closestNode = &node;
					nodeIntersectionPoint = intersectionPoint;
				}
			}
		}
	}
	if (closestNode)
	{
		outIntersectionPoint = GetClosestPointOnNode(*closestNode, nodeIntersectionPoint);
	}
	return closestNode;
}
#include <queue>
const NavMeshNode* NavMesh::GetNodeFromRay(const CU::Ray<float>& aRay, CU::Vector3f& outIntersectionPoint, NavMeshNode** inoutLastTraveledNode) const
{
	if (inoutLastTraveledNode && *inoutLastTraveledNode)
	{
		std::vector<unsigned> visited;
		std::queue<NavMeshNode*> toVisit;

		toVisit.push(*inoutLastTraveledNode);
		unsigned nVisited = 0;
		while (!toVisit.empty() && nVisited <= 19)
		{
			NavMeshNode* current = toVisit.front();
			toVisit.pop();

			if (std::find(visited.begin(), visited.end(), current->myNodeIndex) != visited.end())
				continue;

			nVisited++;
			visited.push_back(current->myNodeIndex);

			CU::Vector3f intersectionPoint;
			if (CU::IntersectionPlaneRay(current->Plane, aRay, intersectionPoint))
			{
				if (IsPointOnNode(*current, intersectionPoint))
				{
					outIntersectionPoint = intersectionPoint;
					*inoutLastTraveledNode = current;
					return current;
				}
			}

			for (NavMeshNode* neighbour : current->myNeighbors)
			{
				toVisit.push(neighbour);
			}
		}
	}


	const NavMeshNode* result = GetNodeFromRayInternal(aRay, outIntersectionPoint);
	if (inoutLastTraveledNode && result)
		*inoutLastTraveledNode = const_cast<NavMeshNode*>(result);
	return result;
}

const NavMeshNode* NavMesh::GetNodeFromPosition(const CU::Vector3f& aPosition, NavMeshNode** inoutLastTraveledNode) const
{
	//Its faste without this... maybe not always??!?

	/*if (inoutLastTraveledNode && *inoutLastTraveledNode)
	{
		std::vector<unsigned> visited;
		std::queue<NavMeshNode*> toVisit;

		toVisit.push(*inoutLastTraveledNode);
		unsigned nVisited = 0;
		while (!toVisit.empty() && nVisited <= 19)
		{
			NavMeshNode* current = toVisit.front();
			toVisit.pop();

			if (std::find(visited.begin(), visited.end(), current->myNodeIndex) != visited.end())
				continue;

			nVisited++;
			visited.push_back(current->myNodeIndex);

		
			if (IsPointOnNode(*current, aPosition))
			{
				*inoutLastTraveledNode = current;
				return current;
			}
		
			for (NavMeshNode* neighbour : current->myNeighbors)
			{
				toVisit.push(neighbour);
			}
		}
	}

	const NavMeshNode* closestNode = nullptr;
	float worldRecord = std::numeric_limits<float>::max();
	CommonUtilities::Vector3f nodeIntersectionPoint;

	for (const NavMeshNode& node : myNodes)
	{
		if (!node.myIsActive)
			continue;


		CU::Vector3f intersectionPoint;
		if (IsPointOnNode(node, intersectionPoint))
		{
			return &node;
		}
		else
		{
			float dist = (intersectionPoint - node.Center).LengthSqr();
			if (dist < worldRecord)
			{
				worldRecord = dist;
				closestNode = &node;
				nodeIntersectionPoint = intersectionPoint;
			}
		}
	}*/
	
	CU::Rayf ray;
	ray.InitWithOriginAndDirection(aPosition + CU::Vector3f{ 0, 99999, 0 }, { 0, -1, 0 });
	CU::Vector3f justARegularVector;
	const NavMeshNode* nodeBelow = GetNodeFromRay(ray, justARegularVector, inoutLastTraveledNode);
	if (nodeBelow)
	{
		return nodeBelow;
	}
	else
	{
		return nullptr;
		//return closestNode;
	}
}

bool NavMesh::IsPointOnNode(const NavMeshNode& aNode, const CU::Vector3f& aPoint) const
{
	CU::Vector3f v0 = aNode.myVertices[2] - aNode.myVertices[0];
	CU::Vector3f v1 = aNode.myVertices[1] - aNode.myVertices[0];
	CU::Vector3f v2 = aPoint - aNode.myVertices[0];

	if (GetVectorRelation(v2, v0) == GetVectorRelation(v2, v1)) //this early out is baaangin'!
	{
		return false;
	}

	float dot00 = v0.Dot(v0);
	float dot01 = v0.Dot(v1);
	float dot02 = v0.Dot(v2);
	float dot11 = v1.Dot(v1);
	float dot12 = v1.Dot(v2);

	float inverseDenominator = 1 / (dot00 * dot11 - dot01 * dot01);
	float u = (dot11 * dot02 - dot01 * dot12) * inverseDenominator;
	float v = (dot00 * dot12 - dot01 * dot02) * inverseDenominator;

	return u >= 0 && v >= 0 && u + v < 1;
}

CU::Vector3f NavMesh::GetClosestPointOnNode(const NavMeshNode& aNode, const CU::Vector3f& aPointOutsideNode) const
{
	CU::Vector3f ab = aNode.myVertices[1] - aNode.myVertices[0];
	CU::Vector3f bc = aNode.myVertices[2] - aNode.myVertices[1];
	CU::Vector3f ca = aNode.myVertices[0] - aNode.myVertices[2];

	CU::Vector3f aToPos = aPointOutsideNode - aNode.myVertices[0];
	CU::Vector3f bToPos = aPointOutsideNode - aNode.myVertices[1];
	CU::Vector3f cToPos = aPointOutsideNode - aNode.myVertices[2];

	if (GetVectorRelation(ab, aToPos) == VectorRelation::Right)
	{
		if (GetVectorRelation(bc, bToPos) == VectorRelation::Right)
		{
			return aNode.myVertices[1];
		}
		else if (GetVectorRelation(ca, cToPos) == VectorRelation::Right)
		{
			return aNode.myVertices[0];
		}
		else
		{
			float dot = ab.Dot(aToPos);
			if (dot <= 0) { return aNode.myVertices[0]; }

			float lengthAlongSide = dot / ab.Length();
			return aNode.myVertices[0] + (ab.GetNormalized() * lengthAlongSide);
		}
	}
	else if (GetVectorRelation(bc, bToPos) == VectorRelation::Right)
	{
		if (GetVectorRelation(ca, cToPos) == VectorRelation::Right)
		{
			return aNode.myVertices[2];
		}
		else
		{
			float dot = bc.Dot(bToPos);
			if (dot <= 0) { return aNode.myVertices[1]; }

			float lengthAlongSide = dot / bc.Length();
			return aNode.myVertices[1] + (bc.GetNormalized() * lengthAlongSide);
		}
	}
	else if (GetVectorRelation(ca, cToPos) == VectorRelation::Right)
	{
		float dot = ca.Dot(cToPos);
		if (dot <= 0) { return aNode.myVertices[2]; }

		float lengthAlongSide = dot / ca.Length();
		return aNode.myVertices[2] + (ca.GetNormalized() * lengthAlongSide);
	}

	return aPointOutsideNode; //point wasn't outside to bloody start with smh
}

void NavMesh::RemoveNotConnectedIslands(const NavMeshNode* aStartNode)
{
	std::vector<bool> nodeBits(myNodes.size(), true);
	auto visit = [](auto& self, unsigned n, std::vector<NavMeshNode>& myNodes, std::vector<bool>& nodeBits) -> void 
		{
			nodeBits[n] = false;
			for (NavMeshNode* node : myNodes[n].myNeighbors)
			{
				if (nodeBits[node->myNodeIndex])
				self(self, node->myNodeIndex, myNodes, nodeBits);
			}
		};
	visit(visit, aStartNode->myNodeIndex, myNodes, nodeBits);
	
	for (size_t i = 0; i < nodeBits.size(); ++i)
	{
		if (nodeBits[i])
			myNodes[i].myIsActive = false;
	}
}

void NavMesh::SetConnections()
{
	//TODO potential gain in removing double for loop and setting both neighbours at once. 
	for (NavMeshNode& node : myNodes)
	{
		if (node.myNeighbors.size() >= 3)
		{
			continue;
		}

		for (NavMeshNode& potentialNeighbor : myNodes)
		{
			if (node.myNodeIndex == potentialNeighbor.myNodeIndex)
			{
				continue;
			}

			if (node.myNeighbors.size() > 0)
			{
				for (NavMeshNode* neighbor : node.myNeighbors)
				{
					if (neighbor->myNodeIndex == potentialNeighbor.myNodeIndex)
					{
						continue;
					}
				}
			}

			unsigned verticesInCommon = 0;

			for (int i = 0; i < node.myVertexIndices.size(); ++i)
			{
				for (int j = 0; j < potentialNeighbor.myVertexIndices.size(); ++j)
				{
					if (node.myVertexIndices[i] == potentialNeighbor.myVertexIndices[j])
					{
						verticesInCommon++;
						break;
					}
				}
			}

			if (verticesInCommon == 2)
			{
				node.myNeighbors.push_back(&potentialNeighbor);
			}
		}
	}
}

Portal NavMesh::GetPortalBetweenNodes(const NavMeshNode* aFromNode, const NavMeshNode* aToNode) const
{
	CU::Vector3f pathForward = aToNode->Center - aFromNode->Center;
	Portal portal;

	bool foundRight = false;
	bool foundLeft = false;

	for (const CU::Vector3f& fromNodeVertex : aFromNode->myVertices)
	{
		if (foundRight && foundLeft)
		{
			break;
		}

		for (const CU::Vector3f& toNodeVertex : aToNode->myVertices)
		{
			if ((fromNodeVertex - toNodeVertex).LengthSqr() < 1.0f)
			{
				CU::Vector3f fromNodeCenterToVertex = (fromNodeVertex - aToNode->Center).GetNormalized();

				VectorRelation relation = GetVectorRelation(pathForward, fromNodeCenterToVertex);

				switch (relation)
				{
				case VectorRelation::Left:
					portal.myLeft = fromNodeVertex;
					foundLeft = true;
					break;
				case VectorRelation::Right:
					portal.myRight = fromNodeVertex;
					foundRight = true;
					break;
				default:
					break;
				}
				break;
			}
		}
	}

	return portal;
}

VectorRelation NavMesh::GetVectorRelation(const CU::Vector3f& aForward, const CU::Vector3f& aVector) const
{
	/*CU::Vector3f right = CU::Vector3f(aForward.z, 0, -aForward.x).GetNormalized();

	CU::Vector3f normalizedVector = aVector.GetNormalized();

	float tolerance = 0.0001f;

	if (right.Dot(normalizedVector) > tolerance)
	{
		return VectorRelation::Right;
	}
	else if (right.Dot(normalizedVector) < -tolerance)
	{
		return VectorRelation::Left;
	}
	else
	{
		return VectorRelation::Aligned;
	}*/

	CU::Vector3f right = CU::Vector3f(aForward.z, 0, -aForward.x);

	float tolerance = 0.00001f;

	if (right.Dot(aVector) > tolerance)
	{
		return VectorRelation::Right;
	}
	else if (right.Dot(aVector) < -tolerance)
	{
		return VectorRelation::Left;
	}
	else
	{
		return VectorRelation::Aligned;
	}
}
