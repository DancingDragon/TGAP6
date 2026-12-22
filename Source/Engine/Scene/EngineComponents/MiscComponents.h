#pragma once
#include <Scene/Component.h>

struct TimeToLive : public Component
{
	float timeToLive = 3;
	bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; };

};