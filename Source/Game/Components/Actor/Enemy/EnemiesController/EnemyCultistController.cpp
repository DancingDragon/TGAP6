#include "EnemyCultistController.h"

#include "Engine.h"
#include "GameTime.h"
#include "AI/Behaviour Tree/BehaviourTreeBaseNodes.h"
#include "Components/Actor/Enemy/EnemyStats.h"

#include "AI/Behaviour Tree/BehaviourTree.h"
#include "Renderer/Renderer.h"
#include "Scene/EngineComponents/AnimationController.h"

EnemyCultistController::~EnemyCultistController()
{
	delete myBehaviourTree;
}

void EnemyCultistController::Start()
{
	BaseEnemyController::Start();

	SetupBehaviourTree();
}

void EnemyCultistController::Update(float aDeltaTime)
{
	BaseEnemyController::Update(aDeltaTime);

	if (myStats->IsDead())
	{
		return;
	}

#ifdef _DEBUG
	Engine::renderer->DrawSphere(GetEntity()->GetTransform()->myPosition, mySafeDistance, CommonUtilities::Vector4f(1, 0, 1, 1));

#endif // _Debug
}

void EnemyCultistController::SetupBehaviourTree()
{
	myBehaviourTree = new BehaviourTree("CultistBehaviourTree");
	myBlackboard = myBehaviourTree->GetBlackboard();

	NodeDescription nodeDesc("HasSeenPlayer", myBehaviourTree);

	std::shared_ptr<BT_DecisionValueNode> hasSeenPlayerNode = std::make_shared<BT_DecisionValueNode>(nodeDesc);
	nodeDesc.Name = "CanAttackPlayer";
	std::shared_ptr <BT_DecisionValueNode> canAttackPlayerNode = std::make_shared<BT_DecisionValueNode>(nodeDesc);
	nodeDesc.Name = "Idle";
	std::shared_ptr <BT_ActionNode> idle = std::make_shared<BT_ActionNode>(nodeDesc);

	nodeDesc.Name = "AttackSequence";
	std::shared_ptr <BT_SequenceNode> attackSequence = std::make_shared<BT_SequenceNode>(nodeDesc);

	nodeDesc.Name = "Charge";
	std::shared_ptr <BT_ActionNode> charge = std::make_shared<BT_ActionNode>(nodeDesc);
	nodeDesc.Name = "RangedAttack";
	std::shared_ptr <BT_ActionNode> attack = std::make_shared<BT_ActionNode>(nodeDesc);
	nodeDesc.Name = "Chase";
	std::shared_ptr <BT_ActionNode> chase = std::make_shared<BT_ActionNode>(nodeDesc);


	hasSeenPlayerNode->SetValue("HasSeenPlayer");
	canAttackPlayerNode->SetValue("CanAttackPlayer");

	canAttackPlayerNode->SetPaths(attackSequence, chase);
	hasSeenPlayerNode->SetPaths(canAttackPlayerNode, idle);

	attackSequence->AddChildren(charge, attack);

	idle->SetAction([this]() {return LookForPlayer(); });
	attack->SetAction([this]() {return RangedAttack(Time::GetDeltaTime()); });
	chase->SetAction([this]() {return ChasePlayer(); });
	charge->SetAction([this]() {return Charge(Time::GetDeltaTime()); });

	//hasSeenPlayerNode.AddChildren( std::make_shared<BT_Node>(canAttackPlayerNode), std::make_shared<BT_Node>(idle));
	//canAttackPlayerNode.AddChildren(std::make_shared<BT_Node>(attack), std::make_shared<BT_Node>(chase));

	myBehaviourTree->SetRoot(hasSeenPlayerNode);
}

BT_Status EnemyCultistController::Charge(float aDeltaTime)
{
	//myAnimatorHandle->GetTree()->SetBool("IsCharging", true);

	if (!myHasChargePos)
	{
		myBlackboard->Set("ChargePos", myBlackboard->Get<EntityHandle>("PlayerHandle")->GetTransform()->myPosition);
		myHasChargePos = true;
	}

#ifdef _DEBUG
	Engine::renderer->DrawBox(myStats->GetAttackHitbox(), myBlackboard->Get<CommonUtilities::Vector3f>("ChargePos"), CommonUtilities::Quaternion(), CommonUtilities::Vector4f(0, 1, 0, 1));
#endif // _Debug

	if (myChargeCountdown > 0)
	{
		myChargeCountdown -= aDeltaTime;

		return BT_Status::Running;
	}

	//myBlackboard->Set("HasCharged", true);
	myChargeCountdown = myTimeToCharge;
	myHasChargePos = false;
	return BT_Status::Success;
}

bool EnemyCultistController::Load(const nlohmann::json& someData)
{
	nlohmann::json custom = someData["Custom"];

	mySafeDistance = custom.contains("SafeDistance") ? custom["SafeDistance"].get<float>() : 300.f;
	myTimeToCharge = custom.contains("TimeToCharge") ? custom["TimeToCharge"].get<float>() : 1.5f;
	myChargeCountdown = myTimeToCharge;

	myHasChargePos = false;
	return BaseEnemyController::Load(someData);
}
