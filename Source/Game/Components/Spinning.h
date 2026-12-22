#pragma once
#include <Scene/Component.h>

#include "Vector3.hpp"

class Spinning : public Component
{
public:
	void Init() override;

	void Update(const float aDeltaTime) override;

	bool Load(const nlohmann::json& someData) override;

private:
	float mySpinSpeed;
	CommonUtilities::Vector3f mySpinDir;
};
