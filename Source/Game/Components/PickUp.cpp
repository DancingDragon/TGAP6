#include "PickUp.h"
#include <Engine.h>
#include <Renderer/Renderer.h>
#include <Scene/Entity.h>
#include <Intersection.hpp>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Physics/PhysicsWorld.h>
#include <Logger.h>
#include <Engine/Inventory/Item.h>
#include <Engine/ResourceSystem/AssetLibrary.h>
using namespace CommonUtilities;


PickUp::~PickUp()
{

}

void PickUp::Start()
{

	auto rb = GetEntity()->AddComponent<Rigidbody>();

	BodyDescription desc;
	desc.isKinematic = true;
	desc.userData = GetEntity();
	desc.position = GetEntity()->GetTransform()->GetPosition();
	desc.rotation = GetEntity()->GetTransform()->GetRotation();
	rb->bodyHandle = Engine::physicsWorld->CreateBody(desc);

	ShapeDescription shapeDesc;
	Filter filter;
	filter.categoryBits = CollisionLayer::Loot;
	shapeDesc.filter = filter;
	shapeDesc.userData = GetEntity();
	shapeDesc.isSensor = true;
	shapeDesc.enableSensorEvents = true;
	auto shape = rb->bodyHandle.CreateSphere(shapeDesc, myRadius);
	rb->shapes.push_back(shape);
	//rb->bodyHandle.
	
}



void PickUp::Update(const float aDeltaTime)
{

}

void PickUp::DrawGizmos()
{
	Vector3f position = GetEntity()->GetTransform()->myPosition;
	Engine::renderer->DrawSphere(position, myRadius-2);
}

bool PickUp::Load(const nlohmann::json& someData)
{
	if (someData.contains("Radius"))
	{
		myRadius = someData["Radius"];
	}

	if (someData.contains("IsHealthPotion"))
	{
		myIsHealthPotion = someData["IsHealthPotion"];
	}

	if (someData.contains("Item"))
	{
		//const auto& itemData = someData["Item"];
		//std::string name = itemData.value("Name", "Unknown Item");
		//std::string desc = itemData.value("Description", "");
		//std::string path = itemData.value("TexturePath", "");
		//int stack = itemData.value("StackAmount", 1);

		//myItem = std::make_shared<Item>(name, desc, path, stack);
	}

	return true;
}

Vector4f PickUp::GetSphere() const
{
	Vector3f position = GetEntity()->GetTransform()->GetPosition();
	return Vector4f(position.x, position.y, position.z, myRadius);
}

bool PickUp::RaycastMe(Vector3f aOrigin, Vector3f aDirection) const
{
	return IntersectionSphereRay(Sphere{ GetSphere() }, { aOrigin, aDirection });
}

float PickUp::GetRadius() const
{
	return myRadius;
}

void PickUp::SetRadius(float aRadius)
{
	myRadius = aRadius;
}

bool PickUp::IsHealthPotion() const
{
	return myIsHealthPotion;
}
