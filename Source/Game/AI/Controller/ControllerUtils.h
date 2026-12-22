#pragma once
#include <CommonUtilities/Vector2.hpp>
#include <vector>

#include "Vector3.hpp"
#include "Scene/ComponentPool.h"
#include "Scene/EntityPool.h"
#include "Scene/EngineComponents/AnimationController.h"

class NavMeshActor;

namespace ControllerUtils
{
	CommonUtilities::Vector3f SeekDesiredVelocity(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget);
	CommonUtilities::Vector3f SeekSteeringForce(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget);

	CommonUtilities::Vector3f FleeDesiredVelocity(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget);
	CommonUtilities::Vector3f FleeSteeringForce(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget);

	CommonUtilities::Vector3f ArriveDesiredVelocity(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget, float aSlowDownDistance);
	CommonUtilities::Vector3f ArriveSteeringForce(const NavMeshActor& aNavmeshActor, const CommonUtilities::Vector3f& aTarget, float aSlowDownDistance);

	CommonUtilities::Vector3f SeparationDesiredVelocity(const NavMeshActor& aNavmeshActor, std::vector<EntityHandle> someNearbyEntities);
	CommonUtilities::Vector3f SeparationSteeringForce(const NavMeshActor& aNavmeshActor,
	                                                  std::vector<EntityHandle> someNearbyNavmeshActors);

	CommonUtilities::Vector3f AlignmentDesiredVelocity(const std::vector<NavMeshActor> someNearbyNavmeshActors);
	CommonUtilities::Vector3f AlignmentSteeringForce(const NavMeshActor& aNavmeshActor,
	                                                 const std::vector<NavMeshActor> someNearbyNavmeshActors);

	std::vector<EntityHandle> GetNearbyNavmeshActors(NavMeshActor mainNavmeshActor, std::vector<EntityHandle> someEntities, float aRange);
	CommonUtilities::Vector3f GetAveragePosition(const std::vector<NavMeshActor> someNearbyNavmeshActors);
}