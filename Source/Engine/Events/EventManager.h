#pragma once

#include <functional>

template<typename ListenerType, typename EventChildType>
using EventReceivedCallback = void(ListenerType::*)(const EventChildType&);

struct EventListener
{
	template<typename ListenerType, typename EventChildType>
	static EventListener Create(ListenerType* aListener, const EventReceivedCallback<ListenerType, EventChildType>& aEventReceivedCallback)
	{
		EventListener listener;
		listener.myListener = aListener;
		listener.myCallback = std::bind([aListener, aEventReceivedCallback](const void* aEvent) { (aListener->*aEventReceivedCallback)(*static_cast<const EventChildType*>(aEvent)); }, std::placeholders::_1);

		return listener;
	}

	void* myListener;
	std::function<void(const void* aEvent)> myCallback;
};

template<typename EventEnumType>
class EventManager
{
public:

	template<typename ListenerType, typename EventChildType>
	void RegisterEventListener(ListenerType* aListener, const EventReceivedCallback<ListenerType, EventChildType>& aEventReceivedCallback);

	void UnregisterEventListener(void* aListener);

	template<typename EventChildType>
	void SendEvent(const EventChildType& aEvent);

private:
	std::unordered_map<EventEnumType, std::vector<EventListener>> myEventListeners;
};

template<typename EventEnumType>
template<typename ListenerType, typename EventChildType>
void EventManager<EventEnumType>::RegisterEventListener(ListenerType* aListener, const EventReceivedCallback<ListenerType, EventChildType>& aEventReceivedCallback)
{
	EventListener eventListener = EventListener::Create(aListener, aEventReceivedCallback);
	myEventListeners[EventChildType::GetStaticType()].push_back(eventListener);
}

template<typename EventEnumType>
void EventManager<EventEnumType>::UnregisterEventListener(void* aListener)
{
	for (auto& entry : myEventListeners)
	{
		std::vector<EventListener>& listeners = entry.second;

		for (int i = 0; i < listeners.size(); i++)
		{
			if (listeners[i].myListener == aListener)
			{
				listeners[i] = listeners[listeners.size() - 1];
				listeners.pop_back();
				break;
			}
		}
	}
}

template<typename EventEnumType>
template<typename EventChildType>
void EventManager<EventEnumType>::SendEvent(const EventChildType& aEvent)
{

	const std::vector<EventListener>* listeners = nullptr;
		
	if (myEventListeners.find(EventChildType::GetStaticType()) != myEventListeners.end())
	{
		listeners = &myEventListeners.at(EventChildType::GetStaticType());
	}


	if (!listeners)
	{
		return;
	}

	for (const EventListener& listener : *listeners)
	{
		listener.myCallback(&aEvent);
	}
}
