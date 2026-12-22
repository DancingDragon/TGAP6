#pragma once
#include <Scene/Component.h>
#include <functional>

enum class EventType
{
	LoadLevel = 0,
	Checkpoint,
	OneWay
};

class Trigger :public Component
{
public:
	void Init() override;

	bool Load(const nlohmann::json& someData) override;
	void BeginSensorEvent(const SensorEvent& aEvent) override;



private:
	std::function<void()> myOnTriggerEvent;
	uint64_t myMask = 0;
};