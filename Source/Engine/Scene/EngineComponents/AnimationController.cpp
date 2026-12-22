#include <Engine.pch.h>
#include "AnimationController.h"
#include "Animator.h"
#include <Engine.h>
#include <Scene/Entity.h>
#include <Scene/Animation/AnimationManager.h>

#define ANIMATION_TREE_JSON_KEY "AnimationTree"

void AnimationController::Init()
{
	/*ComponentHandle<Animator> animator = GetEntity()->GetComponentHandle<Animator>();
	if (animator.IsValid())
	{
		myTree->InitTree(animator);
	}*/
}

void AnimationController::Update(const float aDeltaTime)
{
	if (myTree != nullptr)
	{
		myTree->Update(aDeltaTime);
	}
}

bool AnimationController::Load(const nlohmann::json & someData)
{
	//UNREFERENCED_PARAMETER(someData);
	//std::string jsonKey = ANIMATION_TREE_JSON_KEY;
	const nlohmann::json& custom = someData["Custom"];
	std::string treeName = custom["AnimationTreeName"].get<std::string>();

	//std::string treeName = "PlayerBlockout";

	AnimationTree* tree = Engine::animationManager->GetAnimationTree(treeName);

	if (tree != nullptr)
	{
		myTree = std::make_unique<AnimationTree>(*tree);

		ComponentHandle<Animator> animator = GetEntity()->AddComponent<Animator>();
		if (animator.IsValid())
		{
			myTree->InitTree(animator);
		}

		return true;
	}
	else
	{
		return false;
	}
}

void AnimationController::ResetAnimationTree()
{
	myTree->PlayState(myTree->GetStartState());
}
