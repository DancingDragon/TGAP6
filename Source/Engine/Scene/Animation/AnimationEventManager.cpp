#include "Engine.pch.h"
#include "AnimationEventManager.h"

void AnimationEventManager::SetEventSubscription(const char* aEvent, void* aSubscriber, std::function<void(const AnimationEventData& aData)>&& aFunction)
{
	if (!myEvents.contains(aEvent))
	{
		myEvents.emplace(aEvent, std::unordered_map<void*, std::function<void(const AnimationEventData& aData)>>());
		myEvents[aEvent].emplace(aSubscriber, aFunction);
	}
	else if (!myEvents[aEvent].contains(aSubscriber))
	{
		myEvents[aEvent].emplace(aSubscriber, aFunction);
	}
}

void AnimationEventManager::RemoveEventSubscription(const char* aEvent, void* aSubscriber)
{
	if (myEvents.contains(aEvent))
	{
		if (myEvents[aEvent].contains(aSubscriber))
		{
			myEvents[aEvent].erase(aSubscriber);
		}
	}
}

void AnimationEventManager::RemoveAllEventSubscriptions(void* aSubscriber)
{
	for (auto& entry : myEvents)
	{
		if (entry.second.contains(aSubscriber))
		{
			entry.second.erase(aSubscriber);
		}
	}
}

void AnimationEventManager::ExecuteEvent(const char* aEvent, const AnimationEventData& aData)
{
	if (myEvents.contains(aEvent))
	{
		for (auto& entry : myEvents[aEvent])
		{
			entry.second(aData);
		}
	}
}
