#include "BehaviourTreeBaseNodes.h"
#include "BehaviourTree.h"

const char* BT_Node::GetName()
{
	return myName;
}

Blackboard* BT_Node::AccessBlackboard()
{
	return myTree->GetBlackboard();
}

BT_Status BT_SequenceNode::Execute()
{
	for (std::shared_ptr<BT_Node> btNode : myChildren)
	{
		BT_Status status = btNode->Execute();

		if (status != BT_Status::Success)
		{
			return status;
		}
	}

	return BT_Status::Success;
}

BT_Status BT_SelectorNode::Execute()
{
	for (std::shared_ptr<BT_Node> btNode : myChildren)
	{
		BT_Status status = btNode->Execute();

		if (status != BT_Status::Failure)
		{
			return status;
		}
	}

	return BT_Status::Failure;
}

void BT_DecisionValueNode::SetPaths(const std::shared_ptr<BT_Node>& aTruePath, const std::shared_ptr<BT_Node>& aFalsePath)
{
	myTruePath = aTruePath;
	myFalsePath = aFalsePath;
}
