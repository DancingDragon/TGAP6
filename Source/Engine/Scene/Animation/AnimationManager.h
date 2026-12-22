#pragma once
//#include "AnimatedModel.h"

#include <string>
#include "AnimationTree.h"
#include "AnimationEventManager.h"

class AnimationManager
{
public:
	AnimationManager();
	~AnimationManager() = default;

	AnimationTree* GetAnimationTree(const std::string& aName);

	AnimationEventManager& GetEventManager() { return myEventManager; }
private:
	std::vector<AnimationTree> myAnimationTrees;
	AnimationEventManager myEventManager;
};