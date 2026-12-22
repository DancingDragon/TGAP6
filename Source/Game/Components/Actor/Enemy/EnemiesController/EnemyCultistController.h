#pragma once
#include "BaseEnemyController.h"

class EnemyCultistController : public BaseEnemyController
{
public:
	EnemyCultistController() = default;
	~EnemyCultistController() override;
	void Start() override;
	void Update(float aDeltaTime) override;

	BT_Status Charge(float aDeltaTime);

	bool Load(const nlohmann::json& someData) override;

protected:
	void SetupBehaviourTree() override;

private:
	CommonUtilities::Vector3f myRangedHitbox;
	float mySafeDistance;
	float myTimeToCharge, myChargeCountdown;

	CommonUtilities::Vector3f myChargePos;
	bool myHasChargePos;
};

