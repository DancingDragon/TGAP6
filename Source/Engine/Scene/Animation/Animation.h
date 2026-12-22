#pragma once
#include <vector>
#include <unordered_map>
#include <string>
#include <CommonUtilities/Matrix.hpp>

struct Animation
{
	struct Frame
	{
		std::unordered_map<std::string, CommonUtilities::Matrix4f> transforms;
	};

	std::vector<Frame> frames;
	float duration = 0;
	float framesPerSecond = 0;
};

