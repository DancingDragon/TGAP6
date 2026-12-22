#pragma once
#include <CommonUtilities/Vector3.hpp>

namespace Tga
{
	class DebugDrawer;
}

enum class  eControllerType
{
	PathFollowing,
	Separation
};

class NavMeshActor;

class Controller
{
public:
	Controller(eControllerType aType) { myType = aType; };
	~Controller() = default;

	virtual void UpdateActorData(NavMeshActor& anEntity, const float aDeltaTime) { anEntity; aDeltaTime; };

	virtual CommonUtilities::Vector3f GetDesiredVelocity(const NavMeshActor& anEntity) const = 0;
	virtual CommonUtilities::Vector3f GetSteeringForce(const NavMeshActor& anEntity) const = 0;

	const eControllerType GetType() const { return myType; };

	virtual void DrawDebug(Tga::DebugDrawer& aDebugDrawer, const NavMeshActor& anEntity) { aDebugDrawer, anEntity; };

protected:
	eControllerType myType;
};