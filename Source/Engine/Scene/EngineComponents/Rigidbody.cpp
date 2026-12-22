#include <Engine.pch.h>
#include "Rigidbody.h"
#include <Engine.h>
#include <Physics/PhysicsWorld.h>

Rigidbody::~Rigidbody()
{
	//do we need to check valid??
	Engine::physicsWorld->RemoveBody(bodyHandle);
}

void Rigidbody::SetActive(bool aStatus)
{
	Component::SetActive(aStatus);
	if (aStatus == false)
		bodyHandle.Disable();
	else
		bodyHandle.Enable();
}
