#pragma once
#include "AnimationTreeState.h"

#include <string>

#include "Scene/ComponentPool.h"
class Animator;

struct AnimationVariable
{
	std::string Name;
	bool IsTrigger;

	bool IsActive;
};

class AnimationTree
{
public:
	friend class AnimationManager;
	friend class AnimationTreeState;

	AnimationTree(const std::string& aName, const std::string& aStartState, const std::vector<AnimationVariable>& someVariables);
	AnimationTree(const AnimationTree& aTree);
	~AnimationTree() = default;

	AnimationTree operator=(const AnimationTree& aTree);

	void InitTree(ComponentHandle<Animator> anAnimator);

	// Only used for animation masking and syncing anims
	void InitTree(AnimationTree& aTree);

	void Update(const float aDeltaTime);

	const std::string& GetName();

	AnimationTreeState& GetAnimationState(const std::string& aName);
	const AnimationTreeState& GetAnimationState(const std::string& aName) const;
	AnimationTreeState& GetCurrentAnimationState();
	AnimationTreeState& GetPreviousAnimationState();
	float GetStateDuration(const char* aName);

	AnimationVariable& GetAnimationVariable(const std::string& aName);
	void SetBool(const std::string& aName, const bool aValue);
	void SetTrigger(const std::string& aName, bool aStatus = true);

	void PlayState(const std::string& aName);
	void SetFrameOffsetRange(int aOffsetMin, int aOffsetMax);

	//CoolAnimationPlayer& GetAnimationPlayer();
	
	//CommonUtilities::Vector3f GetJointPos(const std::string& aJointName);

	void SetBlendDuration(float aBlendDuration) { myCurrentBlendDuration = aBlendDuration; }
	float GetBlendDuration() { return myCurrentBlendDuration; }

	float GetCurrentAnimationProgress() const;
	float GetCurrentAnimationDuration() const;

	const std::string& GetStartState() const { return myStartState; }

	float GetExitBlendTime(const char* aStateName) const;
private:
	void AddVariable(const AnimationVariable& anAnimationVariable);

	const std::unordered_map<std::string, AnimationVariable> GetVariables() const;
	const std::vector<AnimationTreeState> GetStates() const;

	const std::string myName;
	const std::string myStartState;

	std::vector<Transition> myGlobalTransitions;
	void AddGlobalTransition(const Transition aTransition);

	ComponentHandle<Animator> myAnimationPlayer;
	bool myShouldUpdateAnimation;

	std::unordered_map<std::string, AnimationVariable> myAnimationVariables;
	std::vector<AnimationTreeState> myAnimationStates;

	int myCurrentState;
	int myPreviousState;

	int myOffsetRangeMin;
	int myOffsetRangeMax;

	float myCurrentBlendDuration;
};