#pragma once
#include <vector>
#include "IdPool.h"
#include <ThirdParty/Box3D/box3d.h>
#include "PhysicsCommon.h"
#include <Vector3.hpp>


//opaque handle to a physics object all zeroes is invalid handle
//struct BodyHandle
//{
//	int index = 0;
//	int version = 0;
//};


class Renderer;
namespace ahh
{
	class Registry;
}



struct PhysicsWorldDescription
{

};

class PhysicsWorld
{

public:
	PhysicsWorld();
	~PhysicsWorld();

	void Init(const PhysicsWorldDescription& aDesc, Renderer* aRenderer = nullptr); //

	void DebugDraw(Renderer* aRenderer);

	void Update(float aDeltaTime);

	BodyHandle CreateBody(const BodyDescription& aDesc);
	bool IsValid(const BodyHandle& aHandle) const;
	void RemoveBody(const BodyHandle& aHandle);

	HeightMapData* CreateHeightMap(const HeightMapDescription& aDesc);
	void DestroyHeightMap(HeightMapData* aHeightMap);

	bool Raycast(CommonUtilities::Vector3f aRayOrigin, CommonUtilities::Vector3f aRayTranslation, RaycastHit& outRayHit, int layerMask = -1) const;

	bool OverlapBox(CommonUtilities::Vector3f aCenter, CommonUtilities::Vector3f aExtents, CommonUtilities::Quaternion aRotation, std::vector<Entity*>& outHits) const;


private:
	b3WorldId myWorldId = {};
	int mySubSteps = 4;
};

