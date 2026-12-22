#pragma once
#include <cassert>
#include <Heap.hpp>
#include "NavMeshStructs.h"

inline std::vector<unsigned> NavMesh_MakePath(unsigned int aStartIndex, unsigned int aGoalIndex, std::vector<NavmeshNodeData*>& aNodeDataMap, std::vector<unsigned>& aPath)
{
	unsigned int backIndex = aGoalIndex;

	while (true)
	{
		aPath.push_back(backIndex);
		if (backIndex == aStartIndex)
		{
			std::reverse(aPath.begin(), aPath.end());
			return aPath;
		}
		else if (aNodeDataMap[backIndex]->parent != nullptr)
		{
			backIndex = aNodeDataMap[backIndex]->parent->myNodeIndex;
		}
		else
		{
			return std::vector<unsigned>();
		}
	}
}
#include <iostream>
inline std::vector<unsigned> NavMesh_CheckNeighbors(unsigned int aStartIndex, unsigned int aEndIndex, CU::MinHeap<NodeWeightPair>& aOpenNodesHeap, std::vector<NavmeshNodeData*>& aNodeDataMap)
{
	NavmeshNodeData* nodeToCheck = nullptr;

	while (true)
	{
		nodeToCheck = aNodeDataMap[aOpenNodesHeap.Dequeue().node->myNodeIndex];

		if (!nodeToCheck)
		{
			return std::vector<unsigned>();
		}

		if (nodeToCheck->node->myNodeIndex == aEndIndex)
		{
			std::vector<unsigned> path;
			path.reserve(aNodeDataMap.size());
			path = NavMesh_MakePath(aStartIndex, aEndIndex, aNodeDataMap, path);
			return path;
		}

		for (const NavMeshNode* neighbor : nodeToCheck->node->myNeighbors)
		{
			if (aNodeDataMap[neighbor->myNodeIndex]->status == Status::Closed)
			{
				continue;
			}

			if (neighbor->myNodeIndex == aEndIndex)
			{
				aNodeDataMap[aEndIndex]->parent = nodeToCheck->node;
			}

			CU::Vector3f endNodeCenter = aNodeDataMap[aEndIndex]->node->Center;
			CU::Vector3f neighborNodeCenter = neighbor->Center;
			CU::Vector3f nodeToCheckCenter = nodeToCheck->node->Center;

			float h = (endNodeCenter - neighborNodeCenter).Length();

			aNodeDataMap[neighbor->myNodeIndex]->status = Status::Open;

			float edgeCost = (nodeToCheckCenter - neighborNodeCenter).Length();

			if (aNodeDataMap[neighbor->myNodeIndex]->g > nodeToCheck->g + edgeCost)
			{
				aNodeDataMap[neighbor->myNodeIndex]->g = nodeToCheck->g + edgeCost;
				aNodeDataMap[neighbor->myNodeIndex]->parent = nodeToCheck->node;
			}

			aNodeDataMap[neighbor->myNodeIndex]->weight = aNodeDataMap[neighbor->myNodeIndex]->g + h;

			NodeWeightPair nodeWeightPair;
			nodeWeightPair.node = neighbor;
			nodeWeightPair.weight = aNodeDataMap[neighbor->myNodeIndex]->weight;
			aOpenNodesHeap.Enqueue(nodeWeightPair);
		}

		nodeToCheck->status = Status::Closed;
		if (aOpenNodesHeap.GetSize() == 0)
		{
			return std::vector<unsigned>();
		}
	}
}

inline std::vector<const NavMeshNode*> NavMesh_AStar(const std::vector<NavMeshNode>& aNodes, unsigned int aStartNodeIndex, unsigned int aEndNodeIndex)
{
	assert(aStartNodeIndex < aNodes.size());
	assert(aEndNodeIndex < aNodes.size());

	CU::MinHeap<NodeWeightPair> openNodesHeap;
	std::vector<NavmeshNodeData*> nodeDataMap;

	for (unsigned i = 0; i < aNodes.size(); ++i)
	{
		NavmeshNodeData* nodeData = new NavmeshNodeData;

		nodeData->node = &aNodes[i];
		nodeDataMap.push_back(nodeData);

		if (i == aStartNodeIndex)
		{
			nodeData->g = 0;
			nodeData->status = Status::Open;
			nodeData->weight = 0;

			NodeWeightPair nodeWeightPair;

			nodeWeightPair.node = nodeData->node;
			nodeWeightPair.weight = nodeData->weight;
			openNodesHeap.Enqueue(nodeWeightPair);
		}
	}

	std::vector<unsigned> indexPath = NavMesh_CheckNeighbors(aStartNodeIndex, aEndNodeIndex, openNodesHeap, nodeDataMap);

	std::vector<const NavMeshNode*> nodePath;
	for (unsigned index : indexPath)
	{
		nodePath.push_back(nodeDataMap[index]->node);
	}

	for (NavmeshNodeData* nD : nodeDataMap)
	{
		delete nD;
	}
	return nodePath;
}