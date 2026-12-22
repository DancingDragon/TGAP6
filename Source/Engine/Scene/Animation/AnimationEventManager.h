#pragma once
#include <unordered_map>
#include "AnimationEvent.h"

#define ANIM_EVENT_FUNC std::function<void(const AnimationEventData& aData)>

class AnimationEventManager
{
public:
	void SetEventSubscription(const char* aEvent, void* aSubscriber, std::function<void(const AnimationEventData& aData)>&& aFunction);
	void RemoveEventSubscription(const char* aEvent, void* aSubscriber);
	void RemoveAllEventSubscriptions(void* aSubscriber);

	void ExecuteEvent(const char* aEvent, const AnimationEventData& aData);
private:
	std::unordered_map<std::string, std::unordered_map<void*, std::function<void(const AnimationEventData& aData)>>> myEvents;
};

