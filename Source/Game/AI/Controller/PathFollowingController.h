#pragma once
#include "Controller.h"

struct PathFollowingData;

class PathFollowingController : public Controller
{
public:
	PathFollowingController();
	~PathFollowingController() = default;

	virtual void UpdateActorData(NavMeshActor& anNavmeshActor, const float aDeltaTime) override;

	CommonUtilities::Vector3f GetDesiredVelocity(const NavMeshActor& anNavmeshActor) const override;
	CommonUtilities::Vector3f GetSteeringForce(const NavMeshActor& anNavmeshActor) const override;

	void DrawDebug(Tga::DebugDrawer& aDebugDrawer, const NavMeshActor& anNavmeshActor) override;

private:
	CommonUtilities::Vector3f GetNormalPoint(CommonUtilities::Vector3f aFuturePos, CommonUtilities::Vector3f aCurrentSegmentStart, CommonUtilities::Vector3f aCurrentSegmentEnd);
	void GetClosestNormalPoint(const CommonUtilities::Vector3f& aFuturePos, const CommonUtilities::Vector3f& anNavmeshActorPos, PathFollowingData& outData);
};
