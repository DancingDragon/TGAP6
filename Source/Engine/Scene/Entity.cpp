#include <Engine.pch.h>
#include "Entity.h"
#include "EntityPool.h"
#include "Scene.h"
#include <cassert>
#include <Physics/PhysicsCommon.h>
#include <Physics/PhysicsWorld.h>

std::vector<Component*>& Entity::GetComponents()
{
	return myComponents;
}

Entity::Entity(std::string aName): myName(aName), myComponents()
{
}

Entity::Entity(): myName("NewEntity"), myComponents()
{
}

Entity::~Entity()
= default;

void Entity::OnInit()
{
	myParent = nullptr;
	myMarkedForDeath = false;
}

void Entity::SetParent(Entity* aNewParent)
{
	if (aNewParent == this)
	{
		return;
	}

	if (aNewParent == myParent)
	{
		return;
	}
	if(myParent != nullptr)
	{
		myParent->myChildren.erase(std::remove(myParent->myChildren.begin(), myParent->myChildren.end(), this), myParent->myChildren.end());
	}
	myParent = aNewParent;
}

void Entity::AddChild(Entity* aChild)
{
	if (aChild == this)
	{
		return;
	}
	aChild->SetParent(this);
	//check dupes
	myChildren.push_back(aChild);
}

Entity* Entity::GetChildAt(int aIndex)
{
	return myChildren[aIndex];
}

int Entity::GetChildCount() const
{
	return static_cast<int>(myChildren.size());
}

EntityHandle Entity::GetHandle()
{
	EntityHandle handle;
	handle.ptr = this;
	handle.index = myIndex;
	handle.version = version;
	//TODO check validity...
	return handle;
}


const std::string& Entity::GetName() const
{
	return myName;
}

void Entity::BeginSensorEvent(const SensorEvent& aEvent)
{
	for (size_t i = 0; i < myBeginSensorEvents.size(); i++)
	{
		myBeginSensorEvents.at(i)->BeginSensorEvent(aEvent);
	}
}

void Entity::EndSensorEvent(const SensorEvent& aEvent)
{
	for (size_t i = 0; i < myEndSensorEvents.size(); i++)
	{
		myEndSensorEvents.at(i)->BeginSensorEvent(aEvent);
	}
}

void Entity::SubscribeBeginSensorEvent(Component* aComponent)
{
	assert(std::find(myComponents.begin(), myComponents.end(), aComponent) != myComponents.end());

	//lönt?? men lägg inte till twice
	if (std::find(myBeginSensorEvents.begin(), myBeginSensorEvents.end(), aComponent) == myBeginSensorEvents.end()) {
		myBeginSensorEvents.push_back(aComponent);
	}
}

void Entity::UnsubscribeBeginSensorEvent(Component* aComponent)
{
	auto it = std::remove(myBeginSensorEvents.begin(), myBeginSensorEvents.end(), aComponent);
	myBeginSensorEvents.erase(it, myBeginSensorEvents.end());
}



void Entity::SubscribeEndSensorEvent(Component* aComponent)
{
	assert(std::find(myComponents.begin(), myComponents.end(), aComponent) != myComponents.end());

	//lönt?? men lägg inte till twice
	if (std::find(myEndSensorEvents.begin(), myEndSensorEvents.end(), aComponent) == myEndSensorEvents.end()) {
		myEndSensorEvents.push_back(aComponent);
	}
}

void Entity::UnsubscribeEndSensorEvent(Component* aComponent)
{
	auto it = std::remove(myEndSensorEvents.begin(), myEndSensorEvents.end(), aComponent);
	myEndSensorEvents.erase(it, myEndSensorEvents.end());
}

void Entity::BeginContactEvent(const ContactEvent& aEvent)
{
	for (size_t i = 0; i < myBeginContactEvents.size(); i++)
	{
		myBeginContactEvents.at(i)->BeginContactEvent(aEvent);
	}
}

void Entity::EndContactEvent(const ContactEvent& aEvent)
{
	aEvent;
}


void Entity::SubscribeBeginContactEvent(Component* aComponent)
{
	assert(std::find(myComponents.begin(), myComponents.end(), aComponent) != myComponents.end());

	//lönt?? men lägg inte till twice
	if (std::find(myBeginContactEvents.begin(), myBeginContactEvents.end(), aComponent) == myBeginContactEvents.end()) {
		myBeginContactEvents.push_back(aComponent);
	}
}

void Entity::UnsubscribeBeginContactEvent(Component* aComponent)
{
	auto it = std::remove(myBeginContactEvents.begin(), myBeginContactEvents.end(), aComponent);
	myBeginContactEvents.erase(it, myBeginContactEvents.end());
}

bool Entity::IsActive() const
{
	return myActive;
}

void Entity::SetActive(const bool aIsActive)
{
	myActive = aIsActive;
}

void Entity::Destroy()
{
	myMarkedForDeath = true;
	//GetScene()->DestroyEntity(GetHandle());
	//EntityHandle handle;
	//handle.ptr = this;
	//handle.index = this->index;
	//handle.version = this->version;
	//assert(myScene);
}

void Entity::OnDelete()
{
	Entity* parent = nullptr;

	SetParent(nullptr);
	for (size_t i = 0; i < myChildren.size(); i++)
	{
		myChildren[i]->SetParent(parent);
	}
	myChildren.clear();

	for (Component* component:myComponents)
	{
		int index = component->index-1;
		int poolId = component->poolId;
		myScene->GetComponentsById(poolId).DestroyComponent(index);
	}
	myComponents.clear();
	myTransform = Transform();
	myBeginSensorEvents.clear();
	myEndSensorEvents.clear();
	myBeginContactEvents.clear();
	myEndContactEvents.clear();
	myIndex = 0;
}





bool EntityHandle::IsValid() const
{
	return ptr != nullptr && ptr->myScene->GetEntities().IsHandleValid(*this);
	//return true;
}

Entity* EntityHandle::Get()
{
	return ptr;
}

EntityPool::Block::Block(size_t aCapacity)
{
	entities = new Entity[aCapacity];
}


