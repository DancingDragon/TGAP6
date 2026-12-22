#pragma once
#include <string>

struct AnimationEventData
{
	int intData;
	float floatData;
	std::string stringData;
};

struct AnimationEvent
{
	std::string name;
	AnimationEventData data;
};