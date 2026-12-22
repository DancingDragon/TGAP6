#include "BaseEnemyController.h"

#include "CommonUtilities.h"
#include "Engine.h"
#include "Components/Actor/NavMeshActor.h"
#include "Renderer/Renderer.h"
#include "Scene/EngineComponents/AnimationController.h"
#include "Scene/EngineComponents/Geometry.h"
#include <Scene/EngineComponents/Rigidbody.h>
#include <Physics/PhysicsWorld.h>
#include <Logger.h>
#include "Components/Actor/Player/PlayerStats.h"

#include "../EnemyStats.h"
#include <Components/PickUp.h>
#include <Engine/Engine.h>
#include <Engine/ResourceSystem/AssetLibrary.h>

#include "AI/Behaviour Tree/BehaviourTree.h"
#include "Components/Manager/EnemyManager.h"
#include <Components/HurtBox.h>

BaseEnemyController::BaseEnemyController()
{
	myAttackCooldownMax = 1;
	myAttackCooldown = myAttackCooldownMax;
	myDeathProgress = 0.0f;
	myDeathFlag = false;

	myBehaviourTree = nullptr;
	myBlackboard = nullptr;

	myChasingPlayer = false;
	myNavmesh = nullptr;
	myGroupID = 0;

	//myEntiety->Get()->GetTransform()->myPosition = CommonUtilities::Vector3f(0.f, 0.f, 0.f);
}

BaseEnemyController::~BaseEnemyController()
{
}

void BaseEnemyController::Start()
{
	Component::Start();

	myNavmesh = GetEntity()->GetScene()->GetNavMesh();
	myNavmeshActorHandle = GetEntity()->GetComponentHandle<NavMeshActor>();

	if (myNavmeshActorHandle.IsValid())
	{
		//myNavmeshActorHandle->AddController(&myPathFollowingController);
		//myNavmeshActorHandle->AddController(&mySeparationController);

		if (myNavmesh)
		{
			CU::Rayf straightDown = { GetEntity()->GetTransform()->myPosition + CU::Vector3f{ 0.f, 99999.f, 0.f },{ 0, -1, 0 } };
			CU::Vector3f position;
			if (myNavmesh->GetNodeFromRay(straightDown, position, &myNavmeshActorHandle->myLastNode) != nullptr)
			{
				GetEntity()->GetTransform()->myPosition = position;
			}
		}
	}
	myStats = GetEntity()->GetComponentHandle<EnemyStats>();

	myPlayerControllerHandle = GetEntity()->GetScene()->GetAnyComponentByType<PlayerController>();
	myPlayerStats = myPlayerControllerHandle->GetEntity()->GetComponentHandle<PlayerStats>();
	myAnimatorHandle = GetEntity()->GetComponentHandle<AnimationController>();

	myEnemyManager = GetEntity()->GetScene()->GetAnyComponentByType<EnemyManager>();
	if (myEnemyManager)
	{
		myEnemyIndex = myEnemyManager->AddEnemyToGroup(myGroupID, this);
		myNavmeshActorHandle->mySeparationSettings.myDetectionRange = myDistanceToEnemies;
		myNavmeshActorHandle->mySeparationSettings.myCoStars = myEnemyManager->GetTotalEnemiesInScene();
	}

	myChasingPlayer = false;

	myRespawnEvent.Init([this](const RespawnEvent& aEvent)
		{
			aEvent;
			myChasingPlayer = false;
			myAnimatorHandle->ResetAnimationTree();
			myAttackCooldown = myAttackCooldownMax;
			myBlackboard->Set<bool>("CanAttackPlayer", false);
		});
	myRespawnEvent.Enable();


	//if (myNavmesh)
	//{
	//	CU::Rayf rayCast;
	//	rayCast.InitWithOriginAndDirection(GetEntity()->GetTransform()->myPosition + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });

	//	CU::Vector3f position;
	//	if (myNavmesh->GetNodeFromRay(rayCast, position) != nullptr)
	//	{
	//		GetEntity()->GetTransform()->myPosition = position;
	//	}
	//}


	auto rb = GetEntity()->AddComponent<Rigidbody>();
	BodyDescription desc;
	desc.isKinematic = true;
	desc.userData = GetEntity();
	desc.position = GetEntity()->GetTransform()->GetPosition();
	desc.rotation = GetEntity()->GetTransform()->GetRotation();
	rb->bodyHandle = Engine::physicsWorld->CreateBody(desc);

	ShapeDescription shapeDesc;
	Filter filter;
	filter.categoryBits = CollisionLayer::Enemy;
	filter.maskBits = CollisionLayer::All;
	shapeDesc.filter = filter;
	shapeDesc.density = 100000.f;
	shapeDesc.userData = GetEntity();
	//shapeDesc.isSensor = true;
	shapeDesc.enableSensorEvents = true;
	shapeDesc.enableContactEvents = true;
	auto shape = rb->bodyHandle.CreateSphere(shapeDesc, 100.f); //add "hitbox"
	rb->shapes.push_back(shape);
	GetEntity()->SubscribeBeginContactEvent(this);
	GetEntity()->SubscribeBeginSensorEvent(this);

	GetEntity()->GetComponent<Geometry>()->transform.Rotate({ 0, 90.f * Mathf::DegToRad, 0 }); //smh why is this needed
	GetEntity()->GetComponent<Geometry>()->transform.Rotate({ 0, 0, 0 }); //smh why is this needed
	GetEntity()->GetComponent<Geometry>()->transform.Translate({ 0, 80, 0 });
}

bool BaseEnemyController::Load(const nlohmann::json& someData)
{
	//myTarget.SetPosition(GetEntity()->GetTransform()->myPosition);

	nlohmann::json custom = someData["Custom"];

	myGroupID = custom.value("GroupID", 0);
	myDistanceToEnemies = custom.value("DistanceToEnemies", 200.f);

	return true;
}

BT_Status BaseEnemyController::LookForPlayer()
{
	float playerDistance = (myPlayerPosition - GetEntity()->GetTransform()->myPosition).Length();
	if (playerDistance < myStats->GetVisionRange()) // Has detected the player
	{
		AlertGroup();

		return BT_Status::Success;
	}

	return BT_Status::Running;
}

BT_Status BaseEnemyController::ChasePlayer()
{
	PathFollowingInData myData = { GetEntity()->GetTransform()->myPosition, &myNavmeshActorHandle->myLastNode };
	PathFollowingInData playerData = { myPlayerPosition, nullptr };
	myNavmesh->CreatePath(myNavmeshActorHandle->myPathData, myData, playerData);

	if (!myBlackboard->Get<bool>("CanAttackPlayer"))
	{
		if (myNavmeshActorHandle->myPathData.Path.size() > 0)
		{
			return BT_Status::Running;
		}

		return BT_Status::Failure;
	}

	myNavmeshActorHandle->myPathData.ReachedEnd = true;
	myNavmeshActorHandle->StopMovement();

	CU::Rayf verticalRayCast;
	verticalRayCast.InitWithOriginAndDirection(GetEntity()->GetTransform()->myPosition + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });

	//CU::Vector3f position;
	//if (myNavmesh->GetNodeFromRay(verticalRayCast, position) != nullptr)
	//{
	//	GetEntity()->GetTransform()->myPosition = position;
	//}
	return BT_Status::Success;
}

void BaseEnemyController::Attack()
{
	myNavmeshActorHandle->CancelPath();

	myAnimatorHandle->GetTree()->SetBool("IsRunning", false);
	myAnimatorHandle->GetTree()->SetTrigger("DoBasicMeleeAttack_A");
}

BT_Status BaseEnemyController::MeleeAttack(const float aDeltaTime)
{
	aDeltaTime;
	Attack();

	UNREFERENCED_PARAMETER(aDeltaTime);

	if (myPlayerControllerHandle.IsValid())
	{
		if (myAttackCooldown <= 0)
		{
			myAttackCooldown = myAttackCooldownMax;
			myPlayerStats->TakeDamage(myStats->GetDamage());
			return BT_Status::Success;
		}
	}

	return BT_Status::Running;
}

BT_Status BaseEnemyController::RangedAttack(float aDeltaTime)
{
	Attack();

	CommonUtilities::Vector3f chargePos = myBlackboard->Get<CommonUtilities::Vector3f>("ChargePos");

#ifdef _DEBUG
	Engine::renderer->DrawBox(myStats->GetAttackHitbox(), chargePos, CommonUtilities::Quaternion(), CommonUtilities::Vector4f(1, 0, 0, 1));
#endif // _Debug

	// Temp code lol :P
	float distanceToCharge = (chargePos - myBlackboard->Get<EntityHandle>("PlayerHandle")->GetTransform()->myPosition).Length();
	if (distanceToCharge <= 100)
	{
		myPlayerStats->TakeDamage(myStats->GetDamage());
	}

	return  BT_Status::Success;
}

bool BaseEnemyController::IsDead(const float aDeltaTime)
{
	if (myStats->IsDead())
	{
		if (!myDeathFlag)
		{
			myNavmeshActorHandle->StopMovement();
			GetEntity()->GetComponent<Rigidbody>()->SetActive(false);

			myAnimatorHandle->GetTree()->SetTrigger("DoDeath");
			myDeathFlag = true;

			////do a ladder of common to rare to legendary ...
			//float dropChance = Random::GetRandomValue();
			//if (dropChance < 0.5f) //data drive from table, how we get that table here?
			//{

			//	//have some table real datadriven..
			//	const char* items[] =
			//	{
			//		"Item Big", "Item Small", "Item Useless", "Item", "awshit"
			//	};

			//	int dropTableSize = 4; //get from somwere...
			//	int dropTableIndex = Random::GetRandomIntRange(0, dropTableSize);

			//	auto drop = GetEntity()->GetScene()->CreateEntity(items[dropTableIndex]);
			//	drop->GetTransform()->myPosition = GetEntity()->GetTransform()->GetPosition();
			//	drop->AddComponent<PickUp>();
			//	Geometry* geometry = drop->AddComponent<Geometry>().Get();
			//	geometry->mesh = Engine::assetLibrary->GetAsset<Mesh>("");
			//	geometry->AddMaterial(0, Engine::assetLibrary->GetAsset<Material>(""));
			//}

			float dropChance = Random::GetRandomValue();
			if (dropChance < 0.5f)
			{
				//Go from legendary to common..
				const char* items[] =
				{
					"Item Big", "Item Small", "Item Useless", "Item", "awshit"
				};

				int dropTableSize = 4;
				int dropTableIndex = Random::GetRandomIntRange(0, dropTableSize);

				const char* chosenItemName = items[dropTableIndex];

				auto drop = GetEntity()->GetScene()->CreateEntity(chosenItemName);
				drop->GetTransform()->myPosition = GetEntity()->GetTransform()->GetPosition();


				auto pickUpComp = drop->AddComponent<PickUp>();

				//temp
				//auto droppedItem = std::make_shared<Item>(
				//	chosenItemName,                                  // Name
				//	"A loot item.",             // Description
				//	"../Content/UI/Assets/T_UI_EnemyHealthBar_01_C.dds",       // Texture Path
				//	1                                                // Stack Amount
				//);
				//pickUpComp->SetItem(droppedItem);

				auto geometryComp = drop->AddComponent<Geometry>();
				if (geometryComp)
				{
					geometryComp->mesh = Engine::assetLibrary->GetAsset<Mesh>("");
					geometryComp->AddMaterial(0, Engine::assetLibrary->GetAsset<Material>(""));
				}
			}
		}

		myDeathProgress += aDeltaTime;
		if (myDeathProgress >= myAnimatorHandle->GetTree()->GetCurrentAnimationDuration())
		{
			GetEntity()->SetActive(false);
		}

		return true;
	}

	return false;
}

void BaseEnemyController::Update(const float aDeltaTime)
{
	if (aDeltaTime > 1.0f)
	{
		return;
	}

	myAttackCooldown -= aDeltaTime;

	if (!myNavmeshActorHandle.IsValid())
	{
		return;
	}

	if (IsDead(aDeltaTime)) return;

	if (!myAnimatorHandle.IsValid())
	{
		return;
	}

	myPlayerPosition = myPlayerControllerHandle->GetEntity()->GetTransform()->myPosition;
	float playerDistance = (myPlayerPosition - GetEntity()->GetTransform()->myPosition).Length();
	myBlackboard->Set("PlayerHandle", std::move(myPlayerControllerHandle->GetEntity()->GetHandle()));
	myBlackboard->Set("PlayerDistance", std::move(playerDistance));
	myBehaviourTree->GetBlackboard()->Set("HasSeenPlayer", myChasingPlayer);
	myBehaviourTree->GetBlackboard()->Set("CanAttackPlayer", playerDistance < myStats->GetAttackRange());


	myBehaviourTree->Behave();

	myAnimatorHandle->GetTree()->SetBool("IsRunning", myChasingPlayer);

	//if (myChasingPlayer)
	//{
	//	if (playerDistance < myStats->GetAttackRange())
	//	{
	//		MeleeAttack(aDeltaTime);

	//		return;
	//	}
	//	ChasePlayer();
	//}
	//else
	//{
	//	
	//}

#ifdef _DEBUG
	Engine::renderer->DrawSphere(GetEntity()->GetTransform()->myPosition, myStats->GetVisionRange(), CommonUtilities::Vector4f(1, 1, 0, 1));
	Engine::renderer->DrawSphere(GetEntity()->GetTransform()->myPosition, myStats->GetAttackRange(), CommonUtilities::Vector4f(1, 0, 0, 1));

#endif // _Debug

	GetEntity()->GetComponent<Rigidbody>()->bodyHandle.SetPosition(GetEntity()->GetTransform()->myPosition);
}

void BaseEnemyController::BeginContactEvent(const ContactEvent& aEvent)
{
	if ((aEvent.categoryBit & CollisionLayer::PlayerProjectile) == 0)
		return;

	Geometry* projGeom = aEvent.other->GetComponent<Geometry>();
	if (!projGeom)
		return;

	AlertGroup();

	const Transform& enemy = *GetEntity()->GetTransform();
	const Transform& proj = *aEvent.other->GetTransform();

	const CU::Vector3f   worldPos = proj.TransformPoint(projGeom->transform.myPosition);
	const CU::Quaternion worldRot = proj.myRotation * projGeom->transform.myRotation;
	const CU::Vector3f   worldScale = proj.myScale * projGeom->transform.myScale;

	const CU::Quaternion invEnemyRot = CU::Quaternion::Inverse(enemy.myRotation);
	CU::Vector3f localPos = (worldPos - enemy.myPosition) * invEnemyRot;
	localPos = { localPos.x / enemy.myScale.x, localPos.y / enemy.myScale.y, localPos.z / enemy.myScale.z };

	ComponentHandle<Geometry> geom = GetEntity()->AddComponent<Geometry>();
	geom->mesh = projGeom->mesh;
	geom->materials = projGeom->materials;
	geom->transform.myPosition = localPos;
	geom->transform.myRotation = invEnemyRot * worldRot;
	geom->transform.myScale = { worldScale.x / enemy.myScale.x,
								   worldScale.y / enemy.myScale.y,
								   worldScale.z / enemy.myScale.z };

	GetEntity()->GetComponent<EnemyStats>()->TakeDamage(aEvent.other->GetComponent<BaseStats>()->GetDamage());

	aEvent.other->Destroy();
}

void BaseEnemyController::BeginSensorEvent(const SensorEvent& aEvent)
{
	if (aEvent.categoryBit & CollisionLayer::HurtBoxes)
		GetEntity()->GetComponent<EnemyStats>()->TakeDamage(aEvent.other->GetComponent<HurtBox>()->GetDamage());
}

void BaseEnemyController::AlertGroup()
{
	if (myEnemyManager)
	{
		myChasingPlayer = true;
		myAnimatorHandle->GetTree()->SetBool("IsIdle", false);
		PathFollowingInData myData = { GetEntity()->GetTransform()->myPosition, &myNavmeshActorHandle->myLastNode };
		PathFollowingInData playerData = { myPlayerPosition, nullptr };
		myNavmesh->CreatePath(myNavmeshActorHandle->myPathData, myData, playerData);
		CU::Vector3f startToEndDir = (myNavmeshActorHandle->myPathData.Path.back() - myNavmeshActorHandle->myPathData.Path.front()).GetNormalized();
		myNavmeshActorHandle->SetVelocity(startToEndDir * myNavmeshActorHandle->GetMaxSpeed());
		std::vector<BaseEnemyController*> enemyControllers = myEnemyManager->GetEnemyGroup(myGroupID);
		for (BaseEnemyController* enemy : enemyControllers)
		{
			enemy->Alerted();
		}
	}
}

void BaseEnemyController::Alerted()
{
	myChasingPlayer = true;
	myBehaviourTree->UpdateRoot();
	PathFollowingInData myData = { GetEntity()->GetTransform()->myPosition, &myNavmeshActorHandle->myLastNode };
	PathFollowingInData playerData = { myPlayerPosition, nullptr };
	myNavmesh->CreatePath(myNavmeshActorHandle->myPathData, myData, playerData);
	CU::Vector3f startToEndDir = (myNavmeshActorHandle->myPathData.Path.back() - myNavmeshActorHandle->myPathData.Path.front()).GetNormalized();
	myNavmeshActorHandle->SetVelocity(startToEndDir * myNavmeshActorHandle->GetMaxSpeed());
}

void BaseEnemyController::UpdateCollisionBox()
{
	myCollisionbox.InitWithMinAndMax
	(
		GetEntity()->GetTransform()->myPosition - CommonUtilities::Vector3f(10.f, 10.f, 10.f),
		GetEntity()->GetTransform()->myPosition + CommonUtilities::Vector3f(10.f, 10.f, 10.f)
	);
}
