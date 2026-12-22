#include "Spinning.h"

#include <iostream>

#include "Scene/Entity.h"

void Spinning::Init()
{

}

void Spinning::Update(const float aDeltaTime)
{
	GetEntity()->GetTransform()->Rotate(mySpinDir * (mySpinSpeed * aDeltaTime));
}

bool Spinning::Load(const nlohmann::json& someData)
{
	nlohmann::json custom = someData["Custom"];

	mySpinSpeed = custom["SpinSpeed"].get<float>();
	mySpinDir.x = custom["SpinDirection"]["x"].get<float>();
	mySpinDir.y = custom["SpinDirection"]["y"].get<float>();
	mySpinDir.z = custom["SpinDirection"]["z"].get<float>();

	return true;
}
