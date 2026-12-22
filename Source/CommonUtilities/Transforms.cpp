#include "CommonUtilities.pch.h"
#include "Transforms.h"

using namespace CommonUtilities;

int Transforms::Create()
{
    int id = transformIdPool.GetId();
    if (id >= positions.size())
    {
		const size_t newSize = static_cast<size_t>(id + 1);
		positions.resize(newSize);
		rotations.resize(newSize);
		scales.resize(newSize);
		localPositions.resize(newSize);
		localRotations.resize(newSize);
		localScales.resize(newSize);
		modelToWorlds.resize(newSize);
		dirtys.Resize(newSize);
		versions.resize(newSize);
    }

	rotations[id] = Quaternion::Identity;
	scales[id] = Vector3f::one;
	localRotations[id] = Quaternion::Identity;
	localScales[id] = Vector3f::one;
	modelToWorlds[id] = Matrix4f::Identity;
	versions[id]++;

    return id;
}

CommonUtilities::Vector3f Transforms::GetPosition(int aIndex) const
{
	return positions[aIndex];
}
