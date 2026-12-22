#pragma once
#include "Controller.h"
#include "Scene/ComponentPool.h"

class SeparationController : public Controller
{
public:
	SeparationController();
	~SeparationController() = default;

	CommonUtilities::Vector3f GetDesiredVelocity(const NavMeshActor& anNavmeshActor) const override;
	CommonUtilities::Vector3f GetSteeringForce(const NavMeshActor& anNavmeshActor) const override;

	void DrawDebug(Tga::DebugDrawer& aDebugDrawer, const NavMeshActor& anNavmeshActor) override;

private:
	
};
