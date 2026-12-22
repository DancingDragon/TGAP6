#pragma once
#include <iostream>
#include <random>
#include "..\Engine\Scene\Component.h"
#include <Engine/Scene/Entity.h>
#include "Components/Actor/Player/PlayerController.h"

#include <AABB3D.hpp>
#include <Events.h>
#include <Events/EventBus.hpp>
#include "AI/Behaviour Tree/BehaviourTreeBaseNodes.h"
#include "AI/Controller/SeparationController.h"

class EnemyManager;
class EnemyStats;
class PlayerStats;
class AnimationController;

//struct Target
//{
//	CommonUtilities::Vector3f myPosition;
//	CommonUtilities::Spheref myCollisionSphere;
//	void Reposition(CommonUtilities::Vector3f anOffset)
//	{
//		std::random_device seed;
//		std::mt19937 rndEngine(seed());
//		std::uniform_int_distribution<int> rndDist(-1000, 1000);
//
//		myPosition.x = static_cast<float>(rndDist(rndEngine)) + anOffset.x;
//		myPosition.z = static_cast<float>(rndDist(rndEngine)) + anOffset.z;
//		myCollisionSphere.InitWithCenterAndRadius(myPosition, 10.f);
//
//	}
//	void SetPosition(CommonUtilities::Vector3f aPosition)
//	{
//		myPosition = aPosition + CommonUtilities::Vector3f(100.f, 0.f, 100.f);
//		myCollisionSphere.InitWithCenterAndRadius(myPosition, 10.f);
//	}
//
//};

class BaseEnemyController : public Component
{
public:
	BaseEnemyController();
	~BaseEnemyController() override;
	void Start() override;
	bool Load(const nlohmann::json& someData) override;

	void Update(float aDeltaTime) override;

	void BeginContactEvent(const ContactEvent& aEvent) override;
	void BeginSensorEvent(const SensorEvent& aEvent) override;

	void AlertGroup();
	void Alerted();

protected:
	BT_Status LookForPlayer();
	BT_Status ChasePlayer();
	void Attack();
	virtual BT_Status MeleeAttack(float aDeltaTime);
	virtual BT_Status RangedAttack(float aDeltaTime);
	bool IsDead(float aDeltaTime);
	virtual void SetupBehaviourTree() = 0;
	BehaviourTree* myBehaviourTree;
	Blackboard* myBlackboard;

	void UpdateCollisionBox();

	const NavMesh* myNavmesh;
	ComponentHandle<NavMeshActor> myNavmeshActorHandle;

	ComponentHandle<EnemyStats> myStats;

	//Target myTarget;

	ComponentHandle<PlayerController> myPlayerControllerHandle;
	ComponentHandle<PlayerStats> myPlayerStats;
	CommonUtilities::Vector3f myPlayerPosition;

	ComponentHandle<AnimationController> myAnimatorHandle;

	CommonUtilities::AABB3D<float> myCollisionbox;

	ComponentHandle<EnemyManager> myEnemyManager;
	int myEnemyIndex;

	int myGroupID;
	float myDistanceToEnemies;

	float myAttackCooldownMax;
	float myAttackCooldown;
	float myDeathProgress;

	bool myChasingPlayer;
	bool myDeathFlag;


	EventBusBinding<RespawnEvent> myRespawnEvent;

};