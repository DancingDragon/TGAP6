#pragma once
#include <Events/EventManager.h>
#include <Vector3.hpp>
struct CheckPointEvent
{
	CommonUtilities::Vector3f RespawnWorldPos;
};

struct RespawnEvent
{};