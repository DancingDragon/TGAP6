#include "EnemyMutateController.h"

#include "GameTime.h"
#include "AI/Behaviour Tree/BehaviourTreeBaseNodes.h"
#include "Components/Actor/Enemy/EnemyStats.h"

#include "AI/Behaviour Tree/BehaviourTree.h"

EnemyMutateController::~EnemyMutateController()
{
	delete myBehaviourTree;
}

void EnemyMutateController::Start()
{
	BaseEnemyController::Start();

	SetupBehaviourTree();
}

void EnemyMutateController::Update(float aDeltaTime)
{
	BaseEnemyController::Update(aDeltaTime);

	if (!myStats.IsValid())
	{
		return;
	}
}

void EnemyMutateController::SetupBehaviourTree()
{
	myBehaviourTree = new BehaviourTree("MutateBehaviourTree");
	myBlackboard = myBehaviourTree->GetBlackboard();

	NodeDescription nodeDesc("HasSeenPlayer", myBehaviourTree);

	std::shared_ptr<BT_DecisionValueNode> hasSeenPlayerNode = std::make_shared<BT_DecisionValueNode>(nodeDesc);
	nodeDesc.Name = "CanAttackPlayer";
	std::shared_ptr <BT_DecisionValueNode> canAttackPlayerNode = std::make_shared<BT_DecisionValueNode>(nodeDesc);
	nodeDesc.Name = "Idle";
	std::shared_ptr <BT_ActionNode> idle = std::make_shared<BT_ActionNode>(nodeDesc);
	
	nodeDesc.Name = "AttackSequence";
	std::shared_ptr <BT_SequenceNode> attackSequence = std::make_shared<BT_SequenceNode>(nodeDesc);

	nodeDesc.Name = "MeleeAttack";
	std::shared_ptr <BT_ActionNode> attack = std::make_shared<BT_ActionNode>(nodeDesc);
	nodeDesc.Name = "Chase";
	std::shared_ptr <BT_ActionNode> chase = std::make_shared<BT_ActionNode>(nodeDesc);
	nodeDesc.Name = "Evade";
	std::shared_ptr <BT_ActionNode> evade = std::make_shared<BT_ActionNode>(nodeDesc);


	hasSeenPlayerNode->SetValue("HasSeenPlayer");
	canAttackPlayerNode->SetValue("CanAttackPlayer");

	canAttackPlayerNode->SetPaths(attackSequence, chase);
	hasSeenPlayerNode->SetPaths(canAttackPlayerNode, idle);

	attackSequence->AddChildren(attack, evade);

	idle->SetAction([this]() {return LookForPlayer(); });
	attack->SetAction([this]() {return MeleeAttack(Time::GetDeltaTime()); });
	chase->SetAction([this]() {return ChasePlayer(); });
	evade->SetAction([this]() {return Evade(Time::GetDeltaTime()); });

	//hasSeenPlayerNode.AddChildren( std::make_shared<BT_Node>(canAttackPlayerNode), std::make_shared<BT_Node>(idle));
	//canAttackPlayerNode.AddChildren(std::make_shared<BT_Node>(attack), std::make_shared<BT_Node>(chase));


	myBehaviourTree->SetRoot(hasSeenPlayerNode);
}

BT_Status EnemyMutateController::Evade(float aDeltaTime)
{
	if (myEvadeCountdown > 0)
	{
		float timer = 1 - (myEvadeCountdown / myTimeToEvade);
		GetEntity()->GetTransform()->myPosition = CommonUtilities::Vector3f::Lerp(myFromEvadePos, myToEvadePos, timer);

		myEvadeCountdown -= aDeltaTime;
		return BT_Status::Running;
	}

	myEvadeCountdown = myTimeToEvade;
	return BT_Status::Success;
}

BT_Status EnemyMutateController::MeleeAttack(float aDeltaTime)
{
	CommonUtilities::Vector3f fromPlayerDir = GetEntity()->GetTransform()->GetPosition() - myBlackboard->Get<EntityHandle>("PlayerHandle")->GetTransform()->GetPosition();
	myToEvadePos = (fromPlayerDir.GetNormalized() * myEvadeDistance) + GetEntity()->GetTransform()->GetPosition();
	myFromEvadePos = GetEntity()->GetTransform()->GetPosition();
	myEvadeCountdown = myTimeToEvade;
	myBehaviourTree->UpdateRoot();

	return BaseEnemyController::MeleeAttack(aDeltaTime);
}

bool EnemyMutateController::Load(const nlohmann::json& someData)
{
	nlohmann::json custom = someData["Custom"];

	myTimeToEvade = custom.contains("TimeToEvade") ? custom["TimeToEvade"].get<float>() : 0.5f;
	myEvadeDistance = custom.contains("EvadeDistance") ? custom["EvadeDistance"].get<float>() : 300.f;
	myEvadeCountdown = myTimeToEvade;

	return BaseEnemyController::Load(someData);
}
