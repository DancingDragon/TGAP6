#include "NavMeshActor.h"
#include <iostream>
#include <Scene/Entity.h>
#include <Engine/Engine.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Renderer/Renderer.h>
#include <AI/Controller/Controller.h>
#include <Intersection.hpp>
#include <Navmesh/NavMesh.h>


#include "Components/Actor/Player/PlayerController.h"

NavMeshActor::~NavMeshActor()
{
}

void NavMeshActor::Init()
{
	Component::Init();
}

void NavMeshActor::Update(const float aDeltaTime)
{
	if (myNavmesh == nullptr)
	{
		return;
	}

	

	for (auto& entry : myControllers)
	{
		entry.second.Controller->UpdateActorData(*this, aDeltaTime);
	}

	CommonUtilities::Vector3f steeringForce = CompoundForce();
	Limit(myMaxForce, steeringForce);
	myAcceleration = steeringForce * myMass;

	myVelocity += (myAcceleration) * aDeltaTime;
	Limit(myMaxSpeed, myVelocity);

	GetEntity()->GetTransform()->myPosition += (myVelocity * aDeltaTime);

	//myVelocity += (myAcceleration * 0.5f) * aDeltaTime;
	//Limit(myMaxSpeed, myVelocity);

	if (myVelocity.LengthSqr() > 0.5f)
	{
		CU::Vector3f currentUprightForward = CU::Vector3f{ myVelocity.x, 0, myVelocity.z };
		GetEntity()->GetTransform()->myRotation = CU::Quaternion::FromDirection(currentUprightForward.GetNormalized());

		CU::Rayf verticalRayCast;
		verticalRayCast.InitWithOriginAndDirection(GetEntity()->GetTransform()->myPosition + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });

		CU::Vector3f position;
		if (myNavmesh->GetNodeFromRay(verticalRayCast, position, &myLastNode) != nullptr)
		{
			GetEntity()->GetTransform()->myPosition.y = position.y;
		}
		position = position;
	}
	//myTransform.SetPosition(myTransform.GetLocalPosition() + (myVelocity * aDeltaTime));

	//if (myVelocity.Length() > 10)
	//{
	//	myRotation = atan2f(myVelocity.y, myVelocity.x);
	//}

#ifdef _DEBUG
	//if (myPathData.Path.size() > 1)
	//{
	//		Engine::renderer->DrawSphere(myPathData.Path[0], myPathSettings.DistanceToEnd);
	//	for (int i = 0; i < myPathData.Path.size() - 1; ++i)
	//	{
	//		Engine::renderer->DrawLine(myPathData.Path[i], myPathData.Path[i + 1], {0, 1, 0, 1});
	//		Engine::renderer->DrawSphere(myPathData.Path[i + 1], myPathSettings.DistanceToEnd);
	//	}
	//}

	//CU::Vector3f pos = GetEntity()->GetTransform()->myPosition;
	//CU::Vector3f velocityGoal = pos + myVelocity;
	//CU::Vector3f steeringGoal = pos + steeringForce;

	//Engine::renderer->DrawLine(pos, velocityGoal, { 0, 0, 1, 1 });
	//Engine::renderer->DrawLine(pos, steeringGoal, { 1, 0, 1, 1 });

	//if (myControllers.contains(eControllerType::Separation))
	//{
	//	
	//	CommonUtilities::Vector3f desiredVelocity = myControllers[eControllerType::Separation].Controller->GetDesiredVelocity(*this);

	//	CommonUtilities::Vector3f steeringForce = myControllers[eControllerType::Separation].Controller->GetSteeringForce(*this);
	//	Limit(myMaxForce, steeringForce);
	//	Engine::renderer->DrawLine(pos, (pos + desiredVelocity), { 1, 0, 0, 1 });
	//	Engine::renderer->DrawLine(pos, (pos + steeringForce), { 0, 1, 0, 1 });
	//}

#endif // _DEBUG	
}

bool NavMeshActor::Load(const nlohmann::json& someData)
{
	myTarget = GetEntity()->GetTransform()->myPosition;


	//someData;
	nlohmann::json custom = someData["Custom"];
	
	myMaxSpeed = custom["MaxSpeed"].get<float>();
	myMaxForce = custom["MaxForce"].get<float>();
	myMass = custom["Mass"].get<float>();
	
	myPathSettings.DistanceToEnd = custom["DistanceToEnd"].get<float>();
	myPathSettings.FutureTargetOffset = custom["FutureTargetOffset"].get<float>();
	myPathSettings.PathWidth = custom["PathWidth"].get<float>();
	
	myPathData.ReachedEnd = true;

	myNavmesh = GetEntity()->GetScene()->GetNavMesh();
	//myMaxSpeed = 400.f; //SHOULDN'T BE HARDCODED
	//myMaxForce = 400.f; //SHOULDN'T BE HARDCODED
	//myMass = 2.0f; //SHOULDN'T BE HARDCODED
	//myPathSettings.DistanceToEnd = 30.f;
	//myPathSettings.FutureTargetOffset = 15.f;
	//myPathSettings.PathWidth = 30.f;
	//myPathData.ReachedEnd = true;
	return true;
}

void NavMeshActor::AddController(Controller* aController)
{
	ControllerWeightPair cwp = { .Controller = aController };
	myControllers.emplace(aController->GetType(), cwp);
}

void NavMeshActor::StopMovement()
{
	myVelocity = CommonUtilities::Vector3f();
}

void NavMeshActor::CancelPath()
{
	StopMovement();
	myPathData.Path.clear();
	myPathData.ReachedEnd = true;
	myPathData.ShouldSteer = false;
}

void NavMeshActor::SetVelocity(const CommonUtilities::Vector3f& aVelocity)
{
	myVelocity = aVelocity;
}

void NavMeshActor::SetWeight(const eControllerType aType, const float aWeight)
{
	if (CheckController(aType))
	{
		myControllers[aType].Weight = aWeight;
	}
}

float NavMeshActor::GetWeight(const eControllerType aType)
{
	if (CheckController(aType))
	{
		return myControllers[aType].Weight;
	}
	else
	{
		return 0;
	}
}

Controller* NavMeshActor::GetController(const eControllerType aType)
{
	if (CheckController(aType))
	{
		return myControllers[aType].Controller;
	}
	else
	{
		return nullptr;
	}
}

void NavMeshActor::SetTarget(const CommonUtilities::Vector3f& aTarget)
{
	myTarget = aTarget;

}

const CommonUtilities::Vector3f NavMeshActor::GetTarget() const
{
	return myTarget;
}

const CommonUtilities::Vector3f NavMeshActor::GetVelocity() const
{
	return myVelocity;
}

const float NavMeshActor::GetMaxSpeed() const
{
	return myMaxSpeed;
}

const float NavMeshActor::GetMaxForce() const
{
	return myMaxForce;
}

CommonUtilities::Vector3f NavMeshActor::CompoundDesired()
{
	CommonUtilities::Vector3f compoundedDesire;

	for (auto& entry : myControllers)
	{
		compoundedDesire += (entry.second.Controller->GetDesiredVelocity(*this) * entry.second.Weight);
	}

	return compoundedDesire;
}

CommonUtilities::Vector3f NavMeshActor::CompoundForce()
{
	CommonUtilities::Vector3f compoundedForce;

	for (auto& entry : myControllers)
	{
		compoundedForce += (entry.second.Controller->GetSteeringForce(*this) * (entry.second.Weight));
	}

	return compoundedForce;
}

void NavMeshActor::Limit(const float aMax, CommonUtilities::Vector3f& aOutVector)
{
	if (aOutVector.Length() > aMax)
	{
		aOutVector = aOutVector.GetNormalized() * aMax;
	}
}

bool NavMeshActor::CheckController(const eControllerType aType)
{
	if (myControllers.contains(aType))
	{
		return true;
	}
	else
	{
		std::cout << "Type does not exist baka!!!" << std::endl;
		return false;
	}
}