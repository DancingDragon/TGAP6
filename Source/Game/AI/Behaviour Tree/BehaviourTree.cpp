#include "BehaviourTree.h"

#include <iostream>

#include "BehaviourTreeBaseNodes.h"
#include "Logger.h"

BehaviourTree::BehaviourTree(const char* aName)
{
	myName = aName;
	myRoot = nullptr;
	myActionNode = nullptr;

	myShouldUpdateRoot = true;
}

void BehaviourTree::SetRoot(std::shared_ptr<BT_Node> aRootNode)
{
	myRoot = aRootNode;
}

void BehaviourTree::Behave()
{
	if (myRoot)
	{
		if (myShouldUpdateRoot)
		{
			myRoot->Execute();
			myShouldUpdateRoot = false;
			return;
		}

		BT_ActionNode* runningNode = myBlackboard.Get<BT_ActionNode*>("RunningNode");
		if (runningNode)
		{
			BT_Status status = runningNode->Execute();

			//std::cout << "Node Name: " << myBlackboard.Get<BT_ActionNode*>("RunningNode")->GetName() << std::endl;

			if (status != BT_Status::Running)
			{
				myShouldUpdateRoot = true;
			}
		}
	}
	else
	{
		Logger::Log(LogVerbosity::Error, "The behaviour tree '{}' is missing a root!", myName);
	}

	//if (!myActionNode)
	//{
	//	myActionNode = myRoot.
	//}
}

void BehaviourTree::UpdateRoot()
{
	myShouldUpdateRoot = true;
}

Blackboard* BehaviourTree::GetBlackboard()
{
	return &myBlackboard;
}
