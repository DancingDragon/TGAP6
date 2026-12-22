#include <Engine.pch.h>

#include "AnimationTreeState.h"
#include "AnimationTree.h"
#include <ResourceSystem/AssetLibrary.h>
#include <Scene/EngineComponents/Animator.h>
#include <Scene/Animation/AnimationManager.h>

AnimationTreeState::AnimationTreeState()
{
	myExitBlend = 0.0f;
	myLatestCheckedAnimationFrame = -1;
}

AnimationTreeState::AnimationTreeState(const std::string& aName, bool aOverwriteGlobal) : myName(aName), myOverwriteGlobal(aOverwriteGlobal)
{
	myAnimationTree = nullptr;
	myExitBlend = 0.0f;
}

AnimationTreeState::~AnimationTreeState()
{
	myAnimationTree = nullptr;
}


void AnimationTreeState::SetAnimation(const std::string& aFilePath, bool aIsLooping, bool aIsFullBody, float aExitBlend)
{
	UNREFERENCED_PARAMETER(aIsFullBody);
	myFilePath = aFilePath;
	myIsLooping = aIsLooping;
	myExitBlend = aExitBlend;
}

void AnimationTreeState::InitState(AnimationTree* anAnimationTree)
{
	myAnimationTree = anAnimationTree;
	myDuration = Engine::assetLibrary->GetAsset<Animation>(myFilePath)->duration;
}

void AnimationTreeState::AddTransition(const Transition aTransition)
{
	myTransitions.emplace_back(aTransition);
}

void AnimationTreeState::AddEvent(AnimationEvent&& aEvent, int aFrame)
{
	if (!myEventsOnSpecificFrames.contains(aFrame))
	{
		myEventsOnSpecificFrames.emplace(aFrame, std::vector<AnimationEvent>());
	}
	myEventsOnSpecificFrames.at(aFrame).emplace_back(aEvent);
}

void AnimationTreeState::OnEnter(int aStartFrame)
{
	//myOnEnter.Invoke();
	myWillTransitionSoon = false;

	if (myAnimationTree->myAnimationPlayer.IsValid())
	{
		myAnimationTree->myAnimationPlayer.Get()->SetAnimation(Engine::assetLibrary->GetAsset<Animation>(myFilePath), myAnimationTree->GetBlendDuration(), aStartFrame);
	}
	//myAnimationTree->myAnimationPlayer->Play(myLayer);
}

void AnimationTreeState::Update(const float aDeltaTime, std::vector<Transition> someGlobalTransitions)
{
	UNREFERENCED_PARAMETER(aDeltaTime);
	//myUpdate.Invoke(aDeltaTime);

	if (!someGlobalTransitions.empty() && !myOverwriteGlobal) // If there are global transitions, they will be checked first
	{
		if (TransitionCheck(someGlobalTransitions))
		{
			return;
		}
	}
	
	TransitionCheck(myTransitions);
	EventCheck();
}

void AnimationTreeState::OnExit()
{
	//myOnExit.Invoke();

	//myAnimationTree->myAnimationPlayer->Stop(myLayer);
}

//Event<>& AnimationTreeState::OnEnterEvent()
//{
//	return myOnEnter;
//}
//
//Event<float>& AnimationTreeState::UpdateEvent()
//{
//	return myUpdate;
//}
//
//Event<>& AnimationTreeState::OnExitEvent()
//{
//	return myOnExit;
//}

AnimationTreeState& AnimationTreeState::operator=(const AnimationTreeState& other)
{
	if (this == &other)
	{
		return *this;
	}

	myName = other.myName;
	myAnimationTree = other.myAnimationTree;

	myTransitions.clear();
	for (size_t i = 0; i < other.myTransitions.size(); i++)
	{
		myTransitions.emplace_back(other.myTransitions[i]);
	}
	
	myFilePath = other.myFilePath;
	myIsLooping = other.myIsLooping;
	//myLayer = other.myLayer;

	return *this;
}

const std::string AnimationTreeState::GetAnimationPath() const
{
	return myFilePath;
}

const std::string& AnimationTreeState::GetName() const
{
	return myName;
}

bool AnimationTreeState::TransitionCheck(const std::vector<Transition>& someTransitions)
{
	for (Transition transition : someTransitions)
	{
		if (transition.TransitionState == myName)
		{
			continue;
		}

		AnimationVariable& variable = myAnimationTree->GetAnimationVariable(transition.VariableName);

		if (variable.IsActive == transition.Expected)
		{
			if (transition.HasExitTime)
			{
				myWillTransitionSoon = true;

				if (myIsLooping)
				{
					if (!myAnimationTree->myAnimationPlayer->IsLoopFinished())
					{
						continue;
					}
				}
				else
				{
					if (!myAnimationTree->myAnimationPlayer->IsFinished(myExitBlend))
					{
						continue;
					}
				}
			}

			if (variable.IsTrigger)
			{
				variable.IsActive = false;
			}

			myAnimationTree->SetBlendDuration(myExitBlend + transition.BlendDuration);
			myAnimationTree->SetFrameOffsetRange(transition.OffsetRangeMin, transition.OffsetRangeMax);
			myAnimationTree->PlayState(transition.TransitionState);

			return true;
		}
	}

	return false;
}

void AnimationTreeState::EventCheck()
{
	int frame = myAnimationTree->myAnimationPlayer->GetFrame();

	if (frame != myLatestCheckedAnimationFrame)
	{
		myLatestCheckedAnimationFrame = frame;
		if (myEventsOnSpecificFrames.contains(frame))
		{
			for (AnimationEvent& event : myEventsOnSpecificFrames.at(frame))
			{
				Engine::animationManager->GetEventManager().ExecuteEvent(event.name.c_str(), event.data);
			}
		}
	}
}
