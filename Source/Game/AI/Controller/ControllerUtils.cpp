#include "ControllerUtils.h"
#include "../../Components/Actor/NavMeshActor.h"
#include <CommonUtilities/Sphere.hpp>

#include "Scene/Entity.h"

CommonUtilities::Vector3f ControllerUtils::SeekDesiredVelocity(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget)
{
	return (aTarget - aNavmeshActor.GetEntity()->GetTransform()->myPosition).GetNormalized() * aNavmeshActor.GetMaxSpeed();
}

CommonUtilities::Vector3f ControllerUtils::SeekSteeringForce(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget)
{
	return SeekDesiredVelocity(aNavmeshActor, aTarget) - aNavmeshActor.GetVelocity();
}

CommonUtilities::Vector3f ControllerUtils::FleeDesiredVelocity(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget)
{
	return ((aTarget - aNavmeshActor.GetEntity()->GetTransform()->myPosition).GetNormalized() * -1.f) * aNavmeshActor.GetMaxSpeed();
}

CommonUtilities::Vector3f ControllerUtils::FleeSteeringForce(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget)
{
	return (FleeDesiredVelocity(aNavmeshActor, aTarget)) - aNavmeshActor.GetVelocity();
}

CommonUtilities::Vector3f ControllerUtils::ArriveDesiredVelocity(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget, const float aSlowDownDistance)
{
	CommonUtilities::Vector3f toTarget = aTarget - aNavmeshActor.GetEntity()->GetTransform()->myPosition;
	if (toTarget.LengthSqr() < 20)
	{
		return toTarget.GetNormalized() * 0.f;
	}

	float maxSpeed = aNavmeshActor.GetMaxSpeed();
	float speed = Mathf::Remap<float>(toTarget.Length(), 0.f, aSlowDownDistance, 0.f, maxSpeed);
	return toTarget.GetNormalized() * speed;
}

CommonUtilities::Vector3f ControllerUtils::ArriveSteeringForce(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget, const float aSlowDownDistance)
{
	return (ArriveDesiredVelocity(aNavmeshActor, aTarget, aSlowDownDistance) - aNavmeshActor.GetVelocity()) * CommonUtilities::Vector3f(150, 150, 150);
}

CommonUtilities::Vector3f ControllerUtils::SeparationDesiredVelocity(const NavMeshActor& aNavmeshActor, const std::vector<EntityHandle> someNearbyEntities)
{
	CommonUtilities::Vector3f desired;


	for (EntityHandle entity : someNearbyEntities)
	{
		if (!entity->IsActive())
		{
			continue;
		}

		desired += FleeDesiredVelocity(aNavmeshActor, entity->GetTransform()->myPosition);
	}

	return desired;
}

CommonUtilities::Vector3f ControllerUtils::SeparationSteeringForce(const NavMeshActor& aNavmeshActor, const std::vector<EntityHandle> someNearbyNavmeshActors)
{
	if (someNearbyNavmeshActors.size() == 0)
	{
		return CommonUtilities::Vector3f();
	}

	return SeparationDesiredVelocity(aNavmeshActor, someNearbyNavmeshActors) - aNavmeshActor.GetVelocity();
}

CommonUtilities::Vector3f ControllerUtils::AlignmentDesiredVelocity(const std::vector<NavMeshActor> someNearbyNavmeshActors)
{
	CommonUtilities::Vector3f aligned;

	for (NavMeshActor NavmeshActor : someNearbyNavmeshActors)
	{
		aligned += NavmeshActor.GetVelocity();
	}

	if (someNearbyNavmeshActors.size() == 0)
	{
		return CommonUtilities::Vector3f();
	}

	return CommonUtilities::Vector3f(aligned.x / someNearbyNavmeshActors.size(), aligned.y / someNearbyNavmeshActors.size(), aligned.z / someNearbyNavmeshActors.size());
}

CommonUtilities::Vector3f ControllerUtils::AlignmentSteeringForce(const NavMeshActor& aNavmeshActor, const std::vector<NavMeshActor> someNearbyNavmeshActors)
{
	return AlignmentDesiredVelocity(someNearbyNavmeshActors) - aNavmeshActor.GetVelocity();
}

std::vector<EntityHandle> ControllerUtils::GetNearbyNavmeshActors(NavMeshActor mainNavmeshActor, const std::vector<EntityHandle> someEntities, const float aRange)
{
	std::vector<EntityHandle> nearbyActors;

	CommonUtilities::Sphere<float> sphere(mainNavmeshActor.GetEntity()->GetTransform()->myPosition, aRange);
	for (EntityHandle entity : someEntities)
	{
		if ((entity->GetTransform()->myPosition.x == mainNavmeshActor.GetEntity()->GetTransform()->myPosition.x) && (entity->GetTransform()->myPosition.y == mainNavmeshActor.GetEntity()->GetTransform()->myPosition.y))
		{
			continue;
		}

		if (sphere.IsInside(entity->GetTransform()->myPosition))
		{
			nearbyActors.push_back(entity);
		}
	}

	return nearbyActors;
}

CommonUtilities::Vector3f ControllerUtils::GetAveragePosition(const std::vector<NavMeshActor> someNearbyNavmeshActors)
{
	CommonUtilities::Vector3f averagePos;

	for (NavMeshActor NavmeshActor : someNearbyNavmeshActors)
	{
		averagePos += NavmeshActor.GetEntity()->GetTransform()->myPosition;
	}

	if (someNearbyNavmeshActors.size() == 0)
	{
		return CommonUtilities::Vector3f();
	}

	return CommonUtilities::Vector3f(averagePos.x / someNearbyNavmeshActors.size(), averagePos.y / someNearbyNavmeshActors.size(), averagePos.z / someNearbyNavmeshActors.size());
}
