#pragma once
#include <string>
#include <vector>
#include "AnimationEvent.h"
struct Transition
{
	std::string TransitionState;

	float BlendDuration = 0.0f;
	bool HasExitTime;
	
	std::string VariableName;
	bool Expected;

	int OffsetRangeMin = 0;
	int OffsetRangeMax = 0;
};

class AnimationTreeState
{
	friend class AnimationTree;

public:
	AnimationTreeState();
	AnimationTreeState(const std::string& aName, bool aOverwriteGlobal);
	~AnimationTreeState();

	void InitState(AnimationTree* anAnimationTree);

	//Event<>& OnEnterEvent();
	//Event<float>& UpdateEvent();
	//Event<>& OnExitEvent();

	AnimationTreeState& operator=(const AnimationTreeState& other);

	float GetDuration() const { return myDuration; }
	const std::string GetAnimationPath() const;
	const std::string& GetName() const;
	bool WillTransitionSoon() { return myWillTransitionSoon; }

private:
	void SetAnimation(const std::string& aFilePath, bool aIsLooping = false, bool aIsFullBody = true, float aExitBlend = 0.0f);

	void AddTransition(const Transition aTransition);
	void AddEvent(AnimationEvent&& aEvent, int aFrame);

	void OnEnter(int aStartFrame = 0);
	void Update(const float aDeltaTime, std::vector<Transition> someGlobalTransitions = {});
	void OnExit();
	bool TransitionCheck(const std::vector<Transition>& someTransitions);
	void EventCheck();
	// TODO: Add isplaying

	std::string myName;
	AnimationTree* myAnimationTree;

	//eAnimationLayer myLayer;
	bool myOverwriteGlobal;

	std::vector <Transition> myTransitions;
	std::unordered_map<int, std::vector<AnimationEvent>> myEventsOnSpecificFrames;

	//Event<> myOnEnter;
	//Event<float> myUpdate;
	//Event<> myOnExit;

	std::string myFilePath;
	bool myIsLooping;
	bool myWillTransitionSoon;
	float myExitBlend;
	float myDuration;
	int myLatestCheckedAnimationFrame;
};