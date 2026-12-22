#pragma once
#include <memory>
#include "ResourceSystem/Blackboard.hpp"

class BT_Node;
class BT_ActionNode;
class Blackboard;

class BehaviourTree
{
public:
	BehaviourTree(const char* aName);
	BehaviourTree() = delete;
	~BehaviourTree() = default;

	BehaviourTree(const BehaviourTree&) = delete;

	BehaviourTree(BehaviourTree&&) = delete;

	BehaviourTree& operator=(const BehaviourTree&) = delete;

	BehaviourTree& operator=(BehaviourTree&&) = delete;

	void SetRoot(std::shared_ptr<BT_Node> aRootNode);

	virtual void Behave();

	void UpdateRoot();

	Blackboard* GetBlackboard();
protected:

private:
	const char* myName;

	std::shared_ptr<BT_Node> myRoot;
	std::shared_ptr<BT_Node> myActionNode;

	Blackboard myBlackboard;

	bool myShouldUpdateRoot;
};

