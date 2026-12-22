#include "SeparationController.h"

// Behöver deg2rad

#include "../../Components/Actor/NavMeshActor.h"
#include "ControllerUtils.h"
#include "Scene/Entity.h"

SeparationController::SeparationController() : Controller(eControllerType::Separation)
{
}

CommonUtilities::Vector3f SeparationController::GetDesiredVelocity(const NavMeshActor& aNavmeshActor) const
{
	return ControllerUtils::SeparationDesiredVelocity(aNavmeshActor, ControllerUtils::GetNearbyNavmeshActors(aNavmeshActor, *aNavmeshActor.mySeparationSettings.myCoStars, aNavmeshActor.mySeparationSettings.myDetectionRange));
}

CommonUtilities::Vector3f SeparationController::GetSteeringForce(const NavMeshActor& aNavmeshActor) const
{
	return ControllerUtils::SeparationSteeringForce(aNavmeshActor, ControllerUtils::GetNearbyNavmeshActors(aNavmeshActor, *aNavmeshActor.mySeparationSettings.myCoStars, aNavmeshActor.mySeparationSettings.myDetectionRange));
}

void SeparationController::DrawDebug(Tga::DebugDrawer& aDebugDrawer, const NavMeshActor& aNavmeshActor)
{
	aDebugDrawer;
	aNavmeshActor;
	//Controller::DrawDebug(aDebugDrawer, aNavmeshActor);

	//CommonUtilities::Vector3f futurePos = aNavmeshActor.GetPos() + (aNavmeshActor.GetVelocity().GetNormalized() * 25.f);
	//aDebugDrawer.DrawCircle(futurePos.ToTga(), 5, { 1, 0, 0, 1 }); // Future pos red
	//aDebugDrawer.DrawCircle(aNavmeshActor.myPathData.NormalPos.ToTga(), 5, { 0, 0, 0, 1 }); // Normal pos black
	//aDebugDrawer.DrawCircle(aNavmeshActor.GetTarget().ToTga(), 5, { 1, 0, 1, 1 }); // Future target purple
}