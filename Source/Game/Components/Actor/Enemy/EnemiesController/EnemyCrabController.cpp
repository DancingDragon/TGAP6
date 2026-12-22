#include "EnemyCrabController.h"

#include "GameTime.h"
#include "AI/Behaviour Tree/BehaviourTreeBaseNodes.h"
#include "Components/Actor/Enemy/EnemyStats.h"

#include "AI/Behaviour Tree/BehaviourTree.h"

EnemyCrabController::~EnemyCrabController()
{
	delete myBehaviourTree;
}

void EnemyCrabController::Start()
{
	BaseEnemyController::Start();

	SetupBehaviourTree();
}

void EnemyCrabController::Update(float aDeltaTime)
{
	BaseEnemyController::Update(aDeltaTime);

	if (!myStats.IsValid())
	{
		return;
	}
}

void EnemyCrabController::SetupBehaviourTree()
{
	myBehaviourTree = new BehaviourTree("CrabBehaviourTree");
	myBlackboard = myBehaviourTree->GetBlackboard();

	NodeDescription nodeDesc("HasSeenPlayer", myBehaviourTree);

	std::shared_ptr<BT_DecisionValueNode> hasSeenPlayerNode = std::make_shared<BT_DecisionValueNode>(nodeDesc);
	nodeDesc.Name = "CanAttackPlayer";
	std::shared_ptr <BT_DecisionValueNode> canAttackPlayerNode = std::make_shared<BT_DecisionValueNode>(nodeDesc);
	nodeDesc.Name = "Idle";
	std::shared_ptr <BT_ActionNode> idle = std::make_shared<BT_ActionNode>(nodeDesc);
	
	nodeDesc.Name = "MeleeAttack";
	std::shared_ptr <BT_ActionNode> attack = std::make_shared<BT_ActionNode>(nodeDesc);
	nodeDesc.Name = "Chase";
	std::shared_ptr <BT_ActionNode> chase = std::make_shared<BT_ActionNode>(nodeDesc);


	hasSeenPlayerNode->SetValue("HasSeenPlayer"); // Could use defines.
	canAttackPlayerNode->SetValue("CanAttackPlayer");

	canAttackPlayerNode->SetPaths(attack, chase);
	hasSeenPlayerNode->SetPaths(canAttackPlayerNode, idle);

	idle->SetAction([this]() {return LookForPlayer(); }); // Use weak reference instead of this pointer
	attack->SetAction([this]() {return MeleeAttack(Time::GetDeltaTime()); });
	chase->SetAction([this]() {return ChasePlayer(); });

	//hasSeenPlayerNode.AddChildren( std::make_shared<BT_Node>(canAttackPlayerNode), std::make_shared<BT_Node>(idle));
	//canAttackPlayerNode.AddChildren(std::make_shared<BT_Node>(attack), std::make_shared<BT_Node>(chase));


	myBehaviourTree->SetRoot(hasSeenPlayerNode);
}

bool EnemyCrabController::Load(const nlohmann::json& someData)
{
	return BaseEnemyController::Load(someData);
}
