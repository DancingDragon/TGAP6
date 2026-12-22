#pragma once
#include <Vector4.hpp>
#include <Frustum.h>
#include <atomic>

struct Geometry;


struct DrawData
{
	Geometry* geometry = nullptr;
	int elementIndex = 0;
	float distance = 0;
};

struct GridCell
{
	static constexpr int MaxBlockCount = 255;
	struct Block
	{
		static constexpr int MaxCount = 255;
		CommonUtilities::Vector4f spheres[MaxCount]; //spheres
		Geometry* entities[MaxCount]{};
		int layers[MaxCount]{};
		//I was having sutch a nice small block before these........... the cell could just be a sparse list at this point.... why page it?
		//int ids[MaxCount]{};
		//int inverseIds[MaxCount]{};
	};

	Block* blocks[MaxBlockCount]={};
	uint8_t blockCounts[MaxBlockCount]={};
	int totalCount = 0;
	int blockCount = 0;

	//for book keeping.. like adding to a cell gives you an Id back to  keep track of the entry...
	std::vector<int> indexes; //indicies? correct latin term?
	std::vector<int> inverseIndexes;
	~GridCell();

	void Destroy();
	void Clear();

	int GetFreeIndex();

	int Add(CommonUtilities::Vector4f aSphere, Geometry* aGeometry, int aLayer);
	void Update(int aId, CommonUtilities::Vector4f aSphere);
	void Remove(int aId);

	int Query(const CommonUtilities::Frustum& aFrustum, std::vector<DrawData>& inoutGeometries) const;

	
};

