#include <Engine.pch.h>
#include "GridCell.h"
#include <cstdint>
#include "EngineComponents/Geometry.h"

using namespace CommonUtilities;

GridCell::~GridCell()
{
	Destroy();
}
void GridCell::Destroy()
{
	for (size_t i = 0; i < MaxBlockCount; i++)
	{
		if (blocks[i]) 
		{
			delete blocks[i];
			blocks[i] = nullptr;
		}
	}
	totalCount = 0;
	blockCount = 0;
}

void GridCell::Clear()
{
	for (size_t i = 0; i < blockCount; i++)
	{
		if (blockCounts[i])
		{
			blockCounts[i] = 0;
		}
	}
	totalCount = 0;
	blockCount = 0;
	indexes.clear();
	inverseIndexes.clear();
}

int GridCell::GetFreeIndex()
{
	if (totalCount >= static_cast<int>(indexes.size()))
	{
		indexes.push_back(totalCount);
		inverseIndexes.push_back(totalCount);
		return totalCount;
	}
	
	int newIndex = inverseIndexes[totalCount]; //points to an avalible id
	indexes[newIndex] = totalCount;
	
	return newIndex;
}

int GridCell::Add(CommonUtilities::Vector4f aSphere, Geometry* aGeometry, int aLayer)
{
	if (totalCount >= Block::MaxCount * GridCell::MaxBlockCount) return -1; //full I think

	int index = GetFreeIndex();
	int blockIndex = index / Block::MaxCount;// blockCount simpler?
	int indexInBlock = index % Block::MaxCount;
	if (blocks[blockIndex] == nullptr)
	{
		blocks[blockIndex] = new Block(); //alloc from an arena if speed is needed
		blockCount++;
	}
	blocks[blockIndex]->entities[indexInBlock] = aGeometry;
	blocks[blockIndex]->spheres[indexInBlock] = aSphere;
	blocks[blockIndex]->layers[indexInBlock] = aLayer;
	blockCounts[blockIndex]++;
	totalCount++;
	return index;
}



void GridCell::Update(int aId, CommonUtilities::Vector4f aSphere)
{
	assert(aId >= 0 && aId < static_cast<int>(indexes.size()));
	int index = indexes[aId];
	assert(index > 0 && index < totalCount);
	int blockIndex = index / Block::MaxCount;// blockCount simpler?
	int indexInBlock = index % Block::MaxCount;
	blocks[blockIndex]->spheres[indexInBlock] = aSphere;
}


void GridCell::Remove(int aId)
{
	assert(aId >= 0 && aId < static_cast<int>(indexes.size()));
	int index = indexes[aId];
	assert(index > 0 && index < totalCount);


	int blockIndex = index / Block::MaxCount;// blockCount simpler?
	int indexInBlock = index % Block::MaxCount;

	Block* lastBlock = blocks[blockCount - 1];
	uint8_t lastIndex = blockCounts[blockCount - 1];
	std::swap(blocks[blockIndex]->entities[indexInBlock], lastBlock->entities[lastIndex]);
	std::swap(blocks[blockIndex]->spheres[indexInBlock], lastBlock->spheres[lastIndex]);
	std::swap(blocks[blockIndex]->layers[indexInBlock], lastBlock->layers[lastIndex]);


	indexes[inverseIndexes.back()] = index; //sparse to dense update
	indexes[aId] = -1;						//current Id invalid
	std::swap(inverseIndexes[index], inverseIndexes.back()); //then update inverse list


	blockCounts[blockCount - 1]--;
	totalCount--;
}


int GridCell::Query(const Frustum& aFrustum, std::vector<DrawData>& inoutEntities) const
{
	int added = 0;
	for (int blockIndex = 0; blockIndex < blockCount; blockIndex++)
	{
		for (int i = 0; i < blockCounts[blockIndex]; i++)
		{
			const Vector4f sphere = blocks[blockIndex]->spheres[i];
			if (aFrustum.Intersect(sphere))
			{
				DrawData data;
				//could I do it better?
				Vector3f planeNormal = aFrustum.myPlanes[Frustum::NEAR_].ToXYZ();
				Vector3f sphereCenter = sphere.ToXYZ();
				float d = planeNormal.Dot(sphereCenter) + aFrustum.myPlanes[Frustum::NEAR_].w;
				data.distance = d;
				data.geometry = blocks[blockIndex]->entities[i];
			
				int numElements = data.geometry->mesh->GetNumElements();
				for (int elementIndex = 0; elementIndex < numElements; elementIndex++)
				{
					data.elementIndex = elementIndex;
					inoutEntities.push_back(data);
				}
				added++;
			}
		}
	}

	std::sort(inoutEntities.begin(), inoutEntities.end(), [](DrawData a, DrawData b)
		{
			int aIndex = a.geometry->mesh->GetElementMaterialIndex(a.elementIndex);
			int bIndex = b.geometry->mesh->GetElementMaterialIndex(b.elementIndex);
			//const MaterialInterface* aMat = a.geometry->materials[aIndex].get();
			//const MaterialInterface* bMat = b.geometry->materials[bIndex].get();
			//if (aMat != bMat)
			//{
			//	return aMat < bMat;
			//}
			const PipelineStateObject* aPSO = &a.geometry->materials[aIndex]->GetPipeline();
			const PipelineStateObject* bPSO = &b.geometry->materials[bIndex]->GetPipeline();
			if (aPSO != bPSO)
			{
				return aPSO < bPSO;
			}
			if (a.geometry->mesh.get() != b.geometry->mesh.get())
			{
				return a.geometry->mesh.get() < b.geometry->mesh.get();
			}
			return a.elementIndex < b.elementIndex;
		});

	return added;
}


