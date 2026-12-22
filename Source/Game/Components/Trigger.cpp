#include "Trigger.h"
#include <Logger.h>
#include <Scene/Entity.h>
#include <ResourceSystem/LevelImporter.h>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Components/Actor/Player/PlayerController.h>
#include <Events/EventBus.hpp>
#include <Events.h>
#include <iostream>
void Trigger::Init()
{
	GetEntity()->SubscribeBeginSensorEvent(this);
	myOnTriggerEvent = []() { LOG("I got hit"); };

}

bool Trigger::Load(const nlohmann::json& someData)
{
	nlohmann::json custom = someData["Custom"];

	if (!custom.contains("EventType"))
		return false;
	switch (static_cast<EventType>(custom["EventType"].get<int>()))
	{
	case EventType::LoadLevel:
	{
		std::string leveltoLoad = custom["LevelToLoad"].get<std::string>() + "_level";
		std::ranges::transform(leveltoLoad, leveltoLoad.begin(), tolower);
		myOnTriggerEvent = [this, leveltoLoad]() 
			{
				GetEntity()->GetScene()->Load(leveltoLoad);
			};
		break;
	}
	case EventType::Checkpoint:
	{
		CommonUtilities::Vector3f pos;
		pos.z = custom["RespawnPosition"]["x"].get<float>();
		pos.x = custom["RespawnPosition"]["y"].get<float>();
		pos.y = custom["RespawnPosition"]["z"].get<float>();

		CU::Rayf verticalRayCast;
		verticalRayCast.InitWithOriginAndDirection(pos + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });

		CU::Vector3f position;
		if (GetEntity()->GetScene()->GetNavMesh()->GetNodeFromRay(verticalRayCast, position) != nullptr)
		{
			pos = position;
		}

		myOnTriggerEvent = [this, pos]() 
			{
				CheckPointEvent cpe;
				cpe.RespawnWorldPos = pos;
				EventBus<CheckPointEvent>::Raise(cpe);
				//GetEntity()->GetScene()->GetAnyComponentByType<PlayerController>()->GetEntity()->GetTransform()->myPosition = pos;
			};
		break;
	}
	case EventType::OneWay:
	{
		CommonUtilities::Vector3f movepos;
		CommonUtilities::Vector3f slidepos;

		movepos.z = custom["MoveToPosition"]["x"].get<float>();
		movepos.x = custom["MoveToPosition"]["y"].get<float>();
		movepos.y = custom["MoveToPosition"]["z"].get<float>();

		slidepos.z = custom["SlideToPosition"]["x"].get<float>();
		slidepos.x = custom["SlideToPosition"]["y"].get<float>();
		slidepos.y = custom["SlideToPosition"]["z"].get<float>();

		CU::Rayf verticalRayCast;
		verticalRayCast.InitWithOriginAndDirection(slidepos + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });

		CU::Vector3f slidePosition;
		if (GetEntity()->GetScene()->GetNavMesh()->GetNodeFromRay(verticalRayCast, slidePosition) != nullptr)
		{
			slidepos = slidePosition;
		}

		myOnTriggerEvent = [this, movepos, slidepos]
			{
				GetEntity()->GetScene()->GetAnyComponentByType<PlayerController>()->AddAction(new OneWayAction(movepos, slidepos));
			};
		break;
	}
	}

	return true;
}

void Trigger::BeginSensorEvent(const SensorEvent& aEvent)
{
	aEvent;
	//if (aEvent.categoryBit & myMask)
		myOnTriggerEvent();

}
