#include <Engine.pch.h>
#include "Mesh.h"
#include <unordered_set>
#include <Renderer/RHI/Objects/Vertex.h>
#include <ResourceSystem/AssetExporter.h>

Mesh::Mesh() = default;
Mesh::~Mesh() = default;

void Mesh::Init(std::string_view aName, std::vector<Element>&& aElementList, std::vector<Vertex>&& aVertexList, std::vector<unsigned>&& aIndexList, CommonUtilities::Vector4f aBoundingSphere)
{
	myName = aName;
	myElements = std::move(aElementList);
	myIndices = std::move(aIndexList);
	myVertices = std::move(aVertexList);
	std::unordered_set<unsigned> materialIds;
	for (const Element& element : myElements)
	{
		materialIds.emplace(element.materialIndex);
	}
	myNumMaterialsSlots = materialIds.size();
	
	//clear/invalidate these?
	//myVertexBuffer.Invalidate();
	//myIndexBuffer.Invalidate();

	myBoundingSphere = aBoundingSphere;

}

void Mesh::SetSkeleton(Mesh::Skeleton&& aSkeleton)
{
	mySkeleton = std::move(aSkeleton);
}

const Mesh::Skeleton& Mesh::GetSkeleton() const
{
	return mySkeleton;
}
Mesh::Skeleton& Mesh::GetSkeleton()
{
	return mySkeleton;
}

const CommonUtilities::Vector4f& Mesh::GetBoundingSphere() const
{
	return myBoundingSphere;
}

void Mesh::SetBoundingSphere(CommonUtilities::Vector4f aSphere)
{
	myBoundingSphere = aSphere;
}

void Mesh::Serialize(Serializer* aSerializer)
{
	sz::Serialize(aSerializer, myName);
	if (aSerializer->isReading)
	{

		unsigned vertCount = 0;
		fread(&vertCount, sizeof(unsigned), 1, aSerializer->filePtr);

		myVertices.resize(vertCount);
		fread(myVertices.data(), sizeof(Vertex) * myVertices.size(), 1, aSerializer->filePtr);

		unsigned elementCount = 0;
		fread(&elementCount, sizeof(unsigned), 1, aSerializer->filePtr);
		myElements.resize(elementCount);
		fread(myElements.data(), sizeof(Element) * myElements.size(), 1, aSerializer->filePtr);

		unsigned indexCount = 0;
		fread(&indexCount, sizeof(unsigned), 1, aSerializer->filePtr);
		myIndices.resize(indexCount);
		fread(myIndices.data(), sizeof(unsigned) * myIndices.size(), 1, aSerializer->filePtr);

		fread(&myNumMaterialsSlots, sizeof(size_t), 1, aSerializer->filePtr);
		fread(&myBoundingSphere, sizeof(CommonUtilities::Vector4f), 1, aSerializer->filePtr);

	}
	else
	{

		unsigned vertCount = static_cast<unsigned>(myVertices.size());
		fwrite(&vertCount, sizeof(unsigned), 1, aSerializer->filePtr);
		fwrite(myVertices.data(), sizeof(Vertex) * myVertices.size(), 1, aSerializer->filePtr);

		unsigned elementCount = static_cast<unsigned>(myElements.size());
		fwrite(&elementCount, sizeof(unsigned), 1, aSerializer->filePtr);
		fwrite(myElements.data(), sizeof(Element) * myElements.size(), 1, aSerializer->filePtr);

		unsigned indexCount = static_cast<unsigned>(myIndices.size());
		fwrite(&indexCount, sizeof(unsigned), 1, aSerializer->filePtr);
		fwrite(myIndices.data(), sizeof(unsigned) * myIndices.size(), 1, aSerializer->filePtr);

		fwrite(&myNumMaterialsSlots, sizeof(size_t), 1, aSerializer->filePtr);
		fwrite(&myBoundingSphere, sizeof(CommonUtilities::Vector4f), 1, aSerializer->filePtr);
	}
	mySkeleton.Serialize(aSerializer);
}

void Mesh::Skeleton::Serialize(Serializer* aSerializer)
{
	if (aSerializer->isReading)
	{
		boneNameToIndex.clear();
		unsigned boneCount = 0;
		fread(&boneCount, sizeof(unsigned), 1, aSerializer->filePtr);
		bones.resize(boneCount);
		//boneNameToIndex.reserve(boneCount);
		size_t index = 0;
		for (Bone& bone : bones)
		{
			fread(&bone.bindPoseInverse, sizeof(CommonUtilities::Matrix4f), 1, aSerializer->filePtr);
			fread(&bone.parentIndex, sizeof(int), 1, aSerializer->filePtr);
			sz::Serialize(aSerializer, bone.name);
			sz::Serialize(aSerializer, bone.children);
			boneNameToIndex.insert({ bone.name, index });
			index++;
		}

	}
	else
	{
		unsigned boneCount = static_cast<unsigned>(bones.size());
		fwrite(&boneCount, sizeof(unsigned), 1, aSerializer->filePtr);
		for (Bone& bone : bones)
		{
			fwrite(&bone.bindPoseInverse, sizeof(CommonUtilities::Matrix4f), 1,  aSerializer->filePtr);
			fwrite(&bone.parentIndex, sizeof(int), 1,  aSerializer->filePtr);
			sz::Serialize(aSerializer, bone.name);
			sz::Serialize(aSerializer, bone.children);
		}

		//no need to save this as it can be reconstructed..

		//for (auto& [name,index] : boneNameToIndex)
		//{
		//	unsigned nameSize = static_cast<unsigned>(name.size());
		//	fwrite(&nameSize, nameSize, 1, aSerializer->filePtr);
		//	fwrite(name.data(), name.size(), 1, aSerializer->filePtr);
		//	fwrite(&index, sizeof(size_t), 1, aSerializer->filePtr);
		//}
		
	}
}
