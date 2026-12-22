#pragma once
#include <unordered_map>
#include <Matrix.hpp>
#include "Buffer.h"

struct Vertex;
struct Serializer;

class Mesh
{
	friend class Renderer;

public:
	struct Element
	{
		unsigned vertexOffset = 0;
		unsigned indexOffset = 0;
		unsigned vertexCount = 0;
		unsigned indexCount = 0;
		unsigned materialIndex = 0;

	};

	struct Skeleton
	{
		struct Bone
		{
			CommonUtilities::Matrix4x4<float> bindPoseInverse;
			int parentIndex = -1;
			std::string name;
			std::vector<unsigned> children;
		};

		std::vector<Bone> bones;
		std::unordered_map<std::string, size_t> boneNameToIndex;

		Bone& GetRootBone() { return bones[0]; }
		void Serialize(Serializer* aSerializer);
	};

	Mesh();
	~Mesh();

	Mesh& operator=(Mesh&) = delete;
	Mesh& operator=(Mesh&&) noexcept = default;

	void Init(std::string_view aName, std::vector<Element>&& aElementList, std::vector<Vertex>&& aVertexList, std::vector<unsigned>&& aIndexList, CommonUtilities::Vector4f aSphere = CommonUtilities::Vector4f::zero);

	int GetNumElements() const { return static_cast<int>(myElements.size()); }
	int GetElementMaterialIndex(int aElementIndex) const { return myElements[aElementIndex].materialIndex; }


	size_t GetNumMaterialsSlots() const { return myNumMaterialsSlots; }
	std::string_view GetName() const { return myName; }

	void SetSkeleton(Skeleton&& mySkeleton);
	Skeleton& GetSkeleton();
	const Skeleton& GetSkeleton() const;

	const std::vector<Vertex>& GetVertices() const { return myVertices; }
	const std::vector<unsigned>& GetIndices() const { return myIndices; }

	const CommonUtilities::Vector4f& GetBoundingSphere() const;
	void SetBoundingSphere(CommonUtilities::Vector4f aSphere);


	void Serialize(Serializer* aSerializer);

private:

	std::string myName;
	std::vector<Vertex> myVertices;
	std::vector<unsigned> myIndices;
	std::vector<Element> myElements;
	CommonUtilities::Vector4f myBoundingSphere; //center(x,y,z) radius(w)
	Skeleton mySkeleton;

	size_t myNumMaterialsSlots = 0;

	mutable Buffer myVertexBuffer;
	mutable Buffer myIndexBuffer;
};