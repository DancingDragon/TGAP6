#include <Engine.pch.h>
#include "Component.h"

#include "Entity.h"

Component::Component():myIsActive(true)
{
}

Component::~Component() = default;

void Component::Init()
{
	
}

void Component::InternalStart()
{
	myIsActive = true;
	Start();
}

void Component::Start()
{

}

void Component::Update(const float aDeltaTime)
{
	aDeltaTime;
}

void Component::DrawGizmos()
{
}

void Component::BeginSensorEvent([[maybe_unused]] const SensorEvent& aEvent)
{
}

void Component::EndSensorEvent([[maybe_unused]] const SensorEvent& aEvent)
{
}

void Component::BeginContactEvent([[maybe_unused]] const ContactEvent& aEvent)
{
}

Entity* Component::GetEntity()
{
	return myEntity;
}
const Entity* Component::GetEntity() const
{
	return myEntity;
}

bool Component::IsActive() const
{
	return myIsActive && GetEntity()->IsActive();
}
void  Component::SetActive(bool aActive)
{
	myIsActive = aActive;
}