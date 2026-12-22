#include "HurtBox.h"
#include <Physics/PhysicsWorld.h>
#include <Engine/Engine.h>

void HurtBox::Init()
{
	GetEntity()->SubscribeBeginSensorEvent(this);
}

void HurtBox::Update(const float aDeltaTime)
{
	if (!myIsTimed)
		return;
	myTimer -= aDeltaTime;
	if (myTimer < 0)
	{
		GetEntity()->Destroy();
	}

	
}

void HurtBox::SetPosition(const CommonUtilities::Vector3f& aNewPos)
{
	auto rb = GetEntity()->GetComponent<Rigidbody>();
	if (rb)
		rb->bodyHandle.SetPosition(aNewPos);
	//TODO: ROt scale fix 
}

#include <Physics/PhysicsCommon.h>
void HurtBox::Scale(const CommonUtilities::Vector3f& aScale)
{
	auto rb = GetEntity()->GetComponent<Rigidbody>();
	for (auto& shape : rb->shapes)
	{
		

	}
}

void HurtBox::BeginSensorEvent(const SensorEvent& aEvent)
{
	SensorEvent se;
	se.other = GetEntity();
	se.categoryBit = myLayer;
	aEvent.other->BeginSensorEvent(se);
}

void HurtBox::EndSensorEvent(const SensorEvent& aEvent)
{
	SensorEvent se;
	se.other = GetEntity();
	se.categoryBit = myLayer;
	aEvent.other->EndSensorEvent(se);
}

ComponentHandle<HurtBox> SpawnHurtbox(Scene& inoutScene, const HurtBoxDesc& aHurtDesc)
{
	static unsigned hurtboxindex = 0;

	EntityHandle eh = inoutScene.CreateEntity(std::format("Hurtbox {:03}", hurtboxindex++).c_str());
	eh->GetTransform()->myPosition = aHurtDesc.Position;
	eh->GetTransform()->myScale = aHurtDesc.Scale;
	eh->GetTransform()->myRotation = aHurtDesc.Rotation;
	auto hurtbox = eh->AddComponent<HurtBox>();
	hurtbox->SetDamage(aHurtDesc.Damage);
	hurtbox->SetDuration(aHurtDesc.Duration);
	hurtbox->SetLayer(aHurtDesc.Layer);
	

	ComponentHandle<Rigidbody> rb = eh->AddComponent<Rigidbody>();
	BodyDescription desc;
	desc.userData = eh.Get(); //this should be added automatically!
	desc.isKinematic = true;
	desc.position = eh->GetTransform()->GetPosition();
	desc.rotation = eh->GetTransform()->GetRotation();
	auto body = Engine::physicsWorld->CreateBody(desc);

	rb->bodyHandle = body;

	ShapeDescription shapeDesc;
	shapeDesc.userData = eh.Get();
	shapeDesc.enableSensorEvents = true;
	shapeDesc.isSensor = true;
	shapeDesc.filter.categoryBits = aHurtDesc.Layer;
	shapeDesc.filter.maskBits = aHurtDesc.CollidesWith;

	auto shape = rb->bodyHandle.CreateBox(shapeDesc, aHurtDesc.Scale);
	rb->shapes.push_back(shape);
	return hurtbox;
}