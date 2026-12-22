#pragma once
#include "Scene.h"
#include "Component.h"
#include "ComponentPool.h"
#include "Transform.h"
#include <cassert>
#include <Physics/PhysicsCommon.h>



class Entity
{
	friend struct EntityHandle;
	friend class EntityPool;
//	friend struct Block;
public:
	void SetParent(Entity* aNewParent);
	Entity* GetChildAt(int aIndex);
	int GetChildCount() const;


	EntityHandle GetHandle();

	void Destroy();

	template<typename T>
	ComponentHandle<T> AddComponent();


	template<typename T>
	T* GetComponent();

	template<typename T>
	ComponentHandle<T> GetComponentHandle();

	Transform* GetComponent() { return &myTransform; }


	Transform* GetTransform() { return &myTransform; }
	const Transform* GetTransform() const { return &myTransform; }

	Scene* GetScene() { return myScene; }
	const Scene* GetScene() const { return myScene; }

	std::vector<Component*>& GetComponents();

	template<typename T>
	ComponentHandle<T> GetAnyComponentByType();

	const std::string& GetName() const;

	[[nodiscard]] bool IsActive() const;
	void SetActive(const bool aIsActive);

	void BeginSensorEvent(const SensorEvent& aEvent);
	void EndSensorEvent(const SensorEvent& aEvent);

	void SubscribeBeginSensorEvent(Component* aComponent);
	void UnsubscribeBeginSensorEvent(Component* aComponent);

	void SubscribeEndSensorEvent(Component* aComponent);
	void UnsubscribeEndSensorEvent(Component* aComponent);


	void BeginContactEvent(const ContactEvent& aEvent);
	void EndContactEvent(const ContactEvent& aEvent);

	void SubscribeBeginContactEvent(Component* aComponent);
	void UnsubscribeBeginContactEvent(Component* aComponent);


	bool _MarkedForDeath() const { return myMarkedForDeath; }
	Entity(std::string);
	Entity();
	~Entity();
private:
	void OnInit();
	void OnDelete();
	void AddChild(Entity* aChild);
	int myIndex = 0;
	int version = 0;
	//the transform is really parent here because transforms care..
	Entity* myParent = nullptr;
	std::vector<Entity*> myChildren;
	Transform myTransform;
	std::vector<Component*> myComponents;
	std::vector<Component*> myBeginSensorEvents;
	std::vector<Component*> myEndSensorEvents;
	std::vector<Component*> myBeginContactEvents;
	std::vector<Component*> myEndContactEvents;
	Scene* myScene = nullptr;
	bool myActive = true;
	bool myMarkedForDeath = false;
	std::string myName;
};


template<typename T>
inline ComponentHandle<T> Entity::AddComponent()
{
	auto& pool = myScene->GetComponents<T>();
	ComponentHandle<T> component = pool.CreateComponent();
	component->myEntity = this;

	myComponents.push_back(component.Get());

	component->Init();

	return component;

}




template<typename T>
inline T* Entity::GetComponent()
{
	for (Component*& myComponent : myComponents)
	{
		if (T* component = dynamic_cast<T*>(myComponent))
		{
			return component;
		}
	}
	return nullptr;
}

template<typename T>
inline ComponentHandle<T> Entity::GetComponentHandle()
{
	for (Component*& myComponent : myComponents)
	{
		if (T* component = dynamic_cast<T*>(myComponent))
		{
			int index = component->index - 1;
			//int poolId = component->poolId;
			return myScene->GetComponents<T>().GetComponentHandle(index);
		}
	}
	return ComponentHandle<T>();
	
}

template<typename T>
inline ComponentHandle<T> Entity::GetAnyComponentByType()
{
	return myScene->GetAnyComponentByType();
}


