#pragma once
#include <unordered_map>

#include "AI/Controller/PathFollowingController.h"
#include "AI/Controller/SeparationController.h"
#include "Events/EventBus.hpp"
#include "Scene/ComponentPool.h"

struct RespawnEvent;
struct EntityHandle;
class BaseEnemyController;

class EnemyManager : public Component
{
public:
	//[[nodiscard]] std::unordered_map<int, std::vector<BaseEnemyController*>> GetEnemyGroups() const;
	std::vector<BaseEnemyController*> GetEnemyGroup(int aGroupID) const;
	int AddEnemyToGroup(int aGroupID, BaseEnemyController* anEnemy);
	void ResetScene();
	void Start() override;
	void Update(const float aDeltaTime) override;
	bool Load(const nlohmann::json& someData) override;
	const std::vector<EntityHandle>* GetTotalEnemiesInScene() const;

private:
	std::unordered_map<int, std::vector<BaseEnemyController*>> myEnemyGroups;
	std::vector<EntityHandle> myTotalEnemies;

	EventBusBinding<RespawnEvent> myRespawnEvent;

	PathFollowingController myPathFollowingController;
	SeparationController mySeparationController;
};

