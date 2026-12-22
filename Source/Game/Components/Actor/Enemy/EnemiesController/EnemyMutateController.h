#pragma once
#include "BaseEnemyController.h"

class EnemyMutateController : public BaseEnemyController
{
public:
	EnemyMutateController() = default;
	~EnemyMutateController() override;
	void Start() override;
	void Update(float aDeltaTime) override;

	bool Load(const nlohmann::json& someData) override;

protected:
	void SetupBehaviourTree() override;

	BT_Status Evade(float aDeltaTime);
	BT_Status MeleeAttack(float aDeltaTime) override;

private:
	float myEvadeDistance;
	float myTimeToEvade;
	float myEvadeCountdown;
	CommonUtilities::Vector3f myToEvadePos;
	CommonUtilities::Vector3f myFromEvadePos;
};

