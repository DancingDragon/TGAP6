#pragma once
#include <functional>
#include <memory>
#include <type_traits>
#include <vector>

#include "ResourceSystem/Blackboard.hpp"

class BehaviourTree;
class Blackboard;

enum class BT_Status
{
	Success,
	Failure,
	Running
};

struct NodeDescription
{
	const char* Name = "Default";
	BehaviourTree* Tree;
};

class BT_Node
{
public: 
	BT_Node() = delete;
	BT_Node(NodeDescription aDesc) : myName(aDesc.Name), myTree(aDesc.Tree) {}
	virtual ~BT_Node() = default;

	virtual BT_Status Execute() { return BT_Status::Failure; };

	template <typename  NodeType> requires std::is_base_of_v<BT_Node, NodeType>
	NodeType* As() { return dynamic_cast<NodeType*>(this); }

	const char* GetName();

protected:
	Blackboard* AccessBlackboard();

	const char* myName;

	BehaviourTree* myTree;
};

class BT_CompositeNode : public BT_Node
{
public:
	BT_CompositeNode(NodeDescription aDesc) : BT_Node(aDesc) {}

	template <typename ...Args> /*requires (std::is_base_of_v<BT_Node, typename  Args::element_type> && ...)*/
		void AddChildren(Args... someChildren)
		{
			for (const auto child : { someChildren... })
			{
				myChildren.push_back(child);
			}
		}

protected:
	std::vector<std::shared_ptr<BT_Node>> myChildren;
};

class BT_SequenceNode final : public BT_CompositeNode
{
public:
	BT_SequenceNode(NodeDescription aDesc) : BT_CompositeNode(aDesc) {}

	BT_Status Execute() override;

};

class BT_SelectorNode final : public BT_CompositeNode
{
public:
	BT_SelectorNode(NodeDescription aDesc) : BT_CompositeNode(aDesc) {}

	BT_Status Execute() override;
};

class BT_ActionNode : public BT_Node
{
public:
	BT_ActionNode(NodeDescription aDesc) : BT_Node(aDesc) {}

	void SetAction(std::function<BT_Status()>&& aFunction) { myAction = aFunction; }
	BT_Status Execute() override { AccessBlackboard()->Set("RunningNode", std::move(this)); return myAction(); }

private:
	std::function<BT_Status()> myAction;
};

class BT_DecisionValueNode : public BT_Node
{
public:
	BT_DecisionValueNode(NodeDescription aDesc) : BT_Node(aDesc) {}

	BT_Status Execute() override { return MakeDecisionValue(); }

	//void SetAction(std::function<bool()> aPredicate) { myDecision = aPredicate; }
	void SetValue(const char* aValue) { myValueToCheck = aValue; }
	void SetPaths(const std::shared_ptr<BT_Node>& aTruePath, const std::shared_ptr<BT_Node>& aFalsePath);

private:
	//BT_Status MakeDecisionAction() const { return myDecision() ? myTruePath->Execute() : myFalsePath->Execute(); }
	BT_Status MakeDecisionValue() { return AccessBlackboard()->Get<bool>(myValueToCheck) ? myTruePath->Execute() : myFalsePath->Execute(); }

	//std::function<bool()> myDecision;
	const char* myValueToCheck;

	std::shared_ptr<BT_Node> myTruePath;
	std::shared_ptr<BT_Node> myFalsePath;
};
