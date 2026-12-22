#pragma once
#include <vector>
#include <functional>


//Use
/*

//define a struct somewhere...

struct EventStructExample
{
	int data;
}

//where you want event
 #include "EventBus.hpp"

	EventBusBinding<EventStructExample> binding;
	binding.Init([](const EventStructExample& aEvent){ aEvent.data; });
	binding.Enable();


//somwere else in code...
 #include "EventBus.hpp"

	EventStructExample example;
	example.data = 1;
	EventBus<EventStructExample>::Raise(example); // will call all bindings lambda thingy


No event types, just events... each event is its own struct so bindings will only get the struct it subscribes on.
Events are sent immiietly, no quing or deferred handling with this system possible


*/



template<typename T>
class EventBusListener
{
public:
	virtual void OnEvent(const T& aEvent) = 0;
	virtual ~EventBusListener() = default;
};


template<typename T>
class EventBus
{
public:
	static void AddListener(EventBusListener<T>* aListener);
	static void RemoveListener(EventBusListener<T>* aListener);
	static void Raise(const T& aEvent);
private:
	static std::vector<EventBusListener<T>*> ourListeners;
};

template<typename T>
class EventBusBinding :public EventBusListener<T>
{
public:

	void Init(std::function<void(const T& aEvent)> aCallback);

	template<typename Func, typename Obj>
	void Init(Func&& aFunction, Obj* aObject);

	void Enable();
	void Disable();

	virtual void OnEvent(const T& aEvent) override;
	virtual ~EventBusBinding();
private:
	std::function<void(const T& aEvent)> myCallback;
};

//********* IMPLEMENTATIONS ****************

template<typename T>
std::vector<EventBusListener<T>*> EventBus<T>::ourListeners;

template<typename T>
inline void EventBus<T>::AddListener(EventBusListener<T>* aListener)
{
	if (aListener == nullptr) return;

	//to avoid duplicates
	for (size_t i = 0; i < ourListeners.size(); i++)
	{
		if (ourListeners[i] == aListener) {
			return;
		}
	}

	ourListeners.push_back(aListener);
}

template<typename T>
inline void EventBus<T>::RemoveListener(EventBusListener<T>* aListener)
{
	if (aListener == nullptr) return;
	for (size_t i = 0; i < ourListeners.size(); i++)
	{
		if (ourListeners[i] == aListener) {
			ourListeners.erase(ourListeners.begin() + i);
			i--; //get duplicates - should not be any!
		}
	}
}

template<typename T>
inline void EventBus<T>::Raise(const T& aEvent)
{
	for (size_t i = 0; i < ourListeners.size(); i++)
	{
		ourListeners[i]->OnEvent(aEvent);
	}
}



template<typename T>
inline EventBusBinding<T>::~EventBusBinding()
{
	Disable();
}

template<typename T>
inline void EventBusBinding<T>::Init(std::function<void(const T& aEvent)> aCallback)
{
	myCallback = aCallback;
	//EventBus<T>::AddListener(this);
}

template<typename T>
template<typename Func, typename Obj>
inline void EventBusBinding<T>::Init(Func&& aFunction, Obj* aObject)
{
	Init(std::bind(aFunction, aObject, std::placeholders::_1));
}

template<typename T>
inline void EventBusBinding<T>::OnEvent(const T& aEvent)
{
	myCallback(aEvent);
}

template<typename T>
inline void EventBusBinding<T>::Enable()
{
	if (myCallback)
	{
		EventBus<T>::AddListener(this);
	}
}

template<typename T>
inline void EventBusBinding<T>::Disable()
{
	if (myCallback)
	{
		EventBus<T>::RemoveListener(this);
	}
}



