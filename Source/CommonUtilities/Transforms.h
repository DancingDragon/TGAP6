#pragma once
#include <Vector.hpp>
#include <Quaternion.h>
#include <Matrix.hpp>
#include <vector>
#include <DynamicBitset.h>
#include <IdPool.h>




//SoA 
struct Transforms
{
public:
	int Create();
	CommonUtilities::Vector3f GetPosition(int aIndex) const;

private:

	std::vector<CommonUtilities::Vector3f> positions;
	std::vector<CommonUtilities::Quaternion> rotations;
	std::vector<CommonUtilities::Vector3f> scales;

	std::vector<CommonUtilities::Vector3f> localPositions;
	std::vector<CommonUtilities::Quaternion> localRotations;
	std::vector<CommonUtilities::Vector3f> localScales;

	std::vector<int> parents;
	std::vector<CommonUtilities::Matrix4f> modelToWorlds;
	DynamicBitset dirtys;

	//std::vector<int> inverseIds;
	std::vector<int> versions;
	IdPool transformIdPool;
};