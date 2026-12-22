#include <Engine.pch.h>

#include "AnimationTree.h"
#include "AnimationManager.h"
#include <filesystem>
#include <fstream>
#include <cassert>
#include <iostream>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include <Scene/EngineComponents/Animator.h>

#include <Config/Config.h>
#include <RandomUtil.h>
#include "Engine.h"

AnimationTree::AnimationTree(const std::string& aName, const std::string& aStartState, const std::vector<AnimationVariable>& someVariables) : myName(aName), myStartState(aStartState)
{
	//myModel = nullptr;
	for (AnimationVariable variable : someVariables)
	{
		AddVariable(variable);
	}


#ifndef _RETAIL
	std::string path = std::string("Character/" + aName + "/" + aName + "Tree.json");
#else
	std::string path = std::string("Character/" + aName + "/Animation/" + aName + ".json");
#endif

	path = Config::ResolveDataPath(path).string();

	nlohmann::json data;

	std::ifstream file(path, std::ios::in);

	if (!file)
	{
		std::cout << "Animation tree " << aName << " cannot be found\n";
		return;
	}
	file >> data; // If the name in the "AnimationTree" json file doensn't match the name of the json file in the "Animation Trees" folder, this will crash.

	file.close();

	for (auto& state : data.items())
	{
		nlohmann::json& currentState = state.value();
		currentState.value("Name", "Default");
		//std::cout << state.value()["Animation"] << std::endl;
		std::string stateName = currentState["Name"].get<std::string>();
		
		bool overwriteGlobal = false;
		if (state.value().contains("OverwriteGlobal"))
		{
			overwriteGlobal = state.value()["OverwriteGlobal"].get<bool>();
		}

		myAnimationStates.emplace_back(stateName, overwriteGlobal); // Creates a state

		bool isLooping = state.value().contains("IsLooping") ? state.value()["IsLooping"].get<bool>() : true;
		bool isFullbody = state.value().contains("IsFullBody") ? state.value()["IsFullBody"].get<bool>() : true;
		float exitBlend = state.value().contains("ExitBlend") ? state.value()["ExitBlend"].get<float>() : 0.f;

		std::string animationPath = "Character/" + aName + "/Animation/" + state.value()["Animation"].get<std::string>();
		animationPath = Config::ResolveDataPath(animationPath).string();
		myAnimationStates[myAnimationStates.size() - 1].SetAnimation(animationPath, isLooping, isFullbody, exitBlend); // Gives the state essentials for animation

		if (state.value().contains("IsGlobal"))
		{
			if (state.value()["IsGlobal"].get<bool>())
			{
				nlohmann::json& transitionArray = currentState["Global Transitions"];
				for (auto& transitions : transitionArray.items())
				{
					bool hasExitTime = false;

					if (state.value().contains("HasExitTime"))
					{
						hasExitTime = state.value()["HasExitTime"].get<bool>();
					}

					float blendDuration = 0.0f;

					if (state.value().contains("BlendDuration"))
					{
						blendDuration = state.value()["BlendDuration"].get<float>();
					}

					std::string variable = "ErrorVariable";
					if (transitions.value().contains("Variable"))
					{
						variable = transitions.value()["Variable"].get<std::string>();
					}
					else
					{
						Logger::Log(LogVerbosity::Error, "{} is missing a variable in a transition for {}!", aName, stateName);
					}

					bool expected = false;
					if (transitions.value().contains("Expected"))
					{
						expected = transitions.value()["Expected"].get<bool>();
					}
					else
					{
						Logger::Log(LogVerbosity::Error, "{} is missing an expected value in a transition for {}!", aName, stateName);
					}

					Transition newTransition = {
					stateName,
					blendDuration,
					hasExitTime,
					variable,
					expected
					};

					AddGlobalTransition(newTransition);
				}
			}
		}

		nlohmann::json& transitionArray = currentState["Transitions"];
		for (auto& transitions : transitionArray.items())
		{
			bool hasExitTime = false;

			if (transitions.value().contains("HasExitTime"))
			{
				hasExitTime = transitions.value()["HasExitTime"].get<bool>();
			}

			float blendDuration = 0.0f;

			if (transitions.value().contains("BlendDuration"))
			{
				blendDuration = transitions.value()["BlendDuration"].get<float>();
			}

			std::string transitionTo = "ErrorState";
			if (transitions.value().contains("TransitionTo"))
			{
				transitionTo = transitions.value()["TransitionTo"].get<std::string>();
			}
			else
			{
				Logger::Log(LogVerbosity::Error, "{} is missing a state to transition to in a transition for {}!", aName, stateName);
			}

			std::string variable = "ErrorVariable";
			if (transitions.value().contains("Variable"))
			{
				variable = transitions.value()["Variable"].get<std::string>();
			}
			else
			{
				Logger::Log(LogVerbosity::Error, "{} is missing a variable in a transition for {}!", aName, stateName);
			}

			bool expected = false;
			if (transitions.value().contains("Expected"))
			{
				expected = transitions.value()["Expected"].get<bool>();
			}
			else
			{
				Logger::Log(LogVerbosity::Error, "{} is missing an expected value in a transition for {}!", aName, stateName);
			}

			int offsetMin = transitions.value().contains("OffsetRangeMin") ? transitions.value()["OffsetRangeMin"].get<int>() : 0;
			int offsetMax = transitions.value().contains("OffsetRangeMax") ? transitions.value()["OffsetRangeMax"].get<int>() : 0;

			Transition newTransition = {
			transitionTo,
			blendDuration,
			hasExitTime,
			variable,
			expected,
			offsetMin,
			offsetMax
			};

			myAnimationStates[myAnimationStates.size() - 1].AddTransition(newTransition);
		}

		nlohmann::json& eventArray = currentState["Events"];
		for (auto& event : eventArray.items())
		{
			std::string eventName = event.value().contains("EventName") ? event.value()["EventName"].get<std::string>() : "";
			int frame = event.value().contains("TriggerFrame") ? event.value()["TriggerFrame"].get<int>() : -1;
			if (frame >= 0)
			{
				AnimationEvent animationEvent;
				animationEvent.name = eventName;
				animationEvent.data.intData = event.value().contains("IntData") ? event.value()["IntData"].get<int>() : 0;
				animationEvent.data.floatData = event.value().contains("FloatData") ? event.value()["FloatData"].get<float>() : 0.0f;
				animationEvent.data.stringData = event.value().contains("StringData") ? event.value()["StringData"].get<std::string>() : "";

				myAnimationStates.back().AddEvent(std::move(animationEvent), frame);
			}
		}
	}

	myCurrentBlendDuration = 0.0f;
}

AnimationTree::AnimationTree(const AnimationTree& aTree) : myName(aTree.myName), myStartState(aTree.myStartState)
{
	myAnimationStates = aTree.GetStates();
	myAnimationVariables = aTree.GetVariables();
	myGlobalTransitions = aTree.myGlobalTransitions;

	myCurrentBlendDuration = aTree.myCurrentBlendDuration;
	myOffsetRangeMin = aTree.myOffsetRangeMin;
	myOffsetRangeMax = aTree.myOffsetRangeMax;
	myCurrentState = aTree.myCurrentState;
	myPreviousState = aTree.myPreviousState;
}

float AnimationTree::GetCurrentAnimationProgress() const
{
	return myAnimationPlayer->GetAnimationProgress(); 
}

float AnimationTree::GetCurrentAnimationDuration() const
{
	return myAnimationPlayer->GetAnimationDuration();
}

float AnimationTree::GetExitBlendTime(const char* aStateName) const
{
	return GetAnimationState(aStateName).myExitBlend;
}

void AnimationTree::AddVariable(const AnimationVariable& anAnimationVariable)
{
	myAnimationVariables.insert({ anAnimationVariable.Name, anAnimationVariable });
}

void AnimationTree::InitTree(ComponentHandle<Animator> anAnimator)
{
	myCurrentState = 0;
	myPreviousState = 0;
	myAnimationPlayer = anAnimator;
	myShouldUpdateAnimation = true;

	for (AnimationTreeState& state : myAnimationStates)
	{
		state.InitState(this);
	}

	PlayState(myStartState);
}

void AnimationTree::InitTree(AnimationTree& aTree)
{
	myAnimationPlayer = aTree.myAnimationPlayer;
	myShouldUpdateAnimation = false;

	for (AnimationTreeState& state : myAnimationStates)
	{
		state.InitState(this);
	}

	PlayState(myStartState);
}

AnimationVariable& AnimationTree::GetAnimationVariable(const std::string& aName)
{
	if (!myAnimationVariables.contains(aName))
	{
		std::cout << "No Animation Variable with the name '" << aName << "' exists in the tree '" << myName << "'!" << std::endl;
		return myAnimationVariables.begin()->second;
	}

	return myAnimationVariables[aName];
}

void AnimationTree::SetBool(const std::string& aName, const bool aValue)
{
	if (!myAnimationVariables.contains(aName))
	{
		std::cout << "No Animation Bool with the name '" << aName << "' exists in the tree '" << myName << "'!" << std::endl;
		return;
	}
	if (myAnimationVariables[aName].IsTrigger)
	{
		std::cout << "'" << aName << "' is not a bool in the tree '" << myName << "'!" << std::endl;
		return;
	}

	myAnimationVariables[aName].IsActive = aValue;
}

void AnimationTree::SetTrigger(const std::string& aName, bool aStatus)
{
	if (!myAnimationVariables.contains(aName))
	{
		std::cout << "No Animation Trigger with the name '" << aName << "' exists in the tree '" << myName << "'!" << std::endl;
		return;
	}
	if (!myAnimationVariables[aName].IsTrigger)
	{
		std::cout << "'" << aName << "' is not a trigger in the tree '" << myName << "'!" << std::endl;
		return;
	}

	myAnimationVariables[aName].IsActive = aStatus;
}

const std::unordered_map<std::string, AnimationVariable> AnimationTree::GetVariables() const
{
	return myAnimationVariables;
}

const std::vector<AnimationTreeState> AnimationTree::GetStates() const
{
	return myAnimationStates;
}


void AnimationTree::AddGlobalTransition(const Transition aTransition)
{
	myGlobalTransitions.emplace_back(aTransition);
}

const std::string& AnimationTree::GetName()
{
	return myName;
}

void AnimationTree::Update(const float aDeltaTime)
{
	myAnimationStates[myCurrentState].Update(aDeltaTime, myGlobalTransitions);
	if (myShouldUpdateAnimation)
	{
		myAnimationPlayer.Get()->Update(aDeltaTime);
	}

	if (myAnimationStates[myCurrentState].myIsLooping == false)
	{
		if (!myAnimationStates[myCurrentState].myWillTransitionSoon && myAnimationPlayer->IsFinished(myAnimationStates[myCurrentState].myExitBlend))
		{
			myCurrentBlendDuration = myAnimationStates[myCurrentState].myExitBlend;
			PlayState(myAnimationStates[myPreviousState].GetName());
		}
	}
}

void AnimationTree::PlayState(const std::string& aName) // Used when we want to transition to new state
{
	int startFrame = 0;

	if (abs(myOffsetRangeMin) + abs(myOffsetRangeMax) > 0)
	{
		startFrame = Random::GetRandomIntRange<int>(myOffsetRangeMin, myOffsetRangeMax);
	}

	for (int i = 0; i < myAnimationStates.size(); i++)
	{
		if (myAnimationStates[i].GetName() == aName)
		{
			myAnimationStates[myCurrentState].OnExit(); // Kan orsaka problem när om state 0 har exit events, fast tbh om vi bara sätter events efter init är det kanske inte något att oroa sig om
			
			if (myAnimationStates[myCurrentState].myIsLooping)
			{
				myPreviousState = myCurrentState;
			}
			myCurrentState = i;
			myAnimationStates[myCurrentState].OnEnter(startFrame);

			return;
		}
	}

	std::cout << "No AnimationState with the name '" << aName << "' exists in the tree '" << myName << "'!" << std::endl;
}

void AnimationTree::SetFrameOffsetRange(int aOffsetMin, int aOffsetMax)
{
	myOffsetRangeMin = aOffsetMin;
	myOffsetRangeMax = aOffsetMax;
}

//CoolAnimationPlayer& AnimationTree::GetAnimationPlayer()
//{
//	return *myAnimationPlayer;
//}

//CommonUtilities::Vector3f AnimationTree::GetJointPos(const std::string& aJointName)
//{
//	Tga::Matrix4x4 joint = myAnimationPlayer->GetModel().GetAnimatedModelInstance().GetModel()->GetSkeleton()->GetJoint(aJointName).BindPoseInverse;
//
//	return CommonUtilities::Vector3f();
//}

AnimationTreeState& AnimationTree::GetAnimationState(const std::string& aName)
{
	for (int i = 0; i < myAnimationStates.size(); i++)
	{
		if (myAnimationStates[i].GetName() == aName)
		{
			return myAnimationStates[i];
		}
	}
	std::cout << "No AnimationState with the name '" << aName << "' exists in the tree '" << myName << "'!" << std::endl;
	return myAnimationStates[0];
}

const AnimationTreeState& AnimationTree::GetAnimationState(const std::string& aName) const
{
	for (int i = 0; i < myAnimationStates.size(); i++)
	{
		if (myAnimationStates[i].GetName() == aName)
		{
			return myAnimationStates[i];
		}
	}
	std::cout << "No AnimationState with the name '" << aName << "' exists in the tree '" << myName << "'!" << std::endl;
	return myAnimationStates[0];
}

AnimationTreeState& AnimationTree::GetCurrentAnimationState()
{
	return myAnimationStates[myCurrentState];
}

AnimationTreeState& AnimationTree::GetPreviousAnimationState()
{
	return myAnimationStates[myPreviousState];
}

float AnimationTree::GetStateDuration(const char* aName)
{
	return GetAnimationState(aName).myDuration;
}
