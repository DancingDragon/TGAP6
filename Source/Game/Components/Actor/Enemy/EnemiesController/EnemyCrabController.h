#pragma once
#include "BaseEnemyController.h"

class EnemyCrabController : public BaseEnemyController
{
public:
	EnemyCrabController() = default;
	~EnemyCrabController() override ;
	void Start() override;
	void Update(float aDeltaTime) override;

	bool Load(const nlohmann::json& someData) override;

protected:
	void SetupBehaviourTree() override;
private:
	
};

