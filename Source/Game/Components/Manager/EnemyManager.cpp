#include "EnemyManager.h"
#include "../Actor/Enemy/EnemiesController/BaseEnemyController.h"
#include <Events.h>

std::vector<BaseEnemyController*> EnemyManager::GetEnemyGroup(int aGroupID) const
{
	if (!myEnemyGroups.contains(aGroupID))
	{
		std::cout << "No enemy group with the ID '" << std::to_string(aGroupID) << "' exists!'" << std::endl;
		return myEnemyGroups.begin()->second;
	}

	return myEnemyGroups.at(aGroupID);
}

int EnemyManager::AddEnemyToGroup(int aGroupID, BaseEnemyController* anEnemy)
{
	if (!myEnemyGroups.contains(aGroupID))
	{
		myEnemyGroups.emplace(aGroupID, std::vector<BaseEnemyController*>());
	}

	myEnemyGroups[aGroupID].push_back(anEnemy);
	myTotalEnemies.push_back(anEnemy->GetEntity()->GetHandle());
	ComponentHandle<NavMeshActor> actor = anEnemy->GetEntity()->GetComponentHandle<NavMeshActor>();
	actor->AddController(&myPathFollowingController);
	//actor->AddController(&mySeparationController);

	return static_cast<int>(myTotalEnemies.size()) - 1;
}

void EnemyManager::ResetScene()
{
	for (EntityHandle enemy : myTotalEnemies)
	{
		enemy->SetActive(true);
	}
}

void EnemyManager::Start()
{
	Component::Start();

	myRespawnEvent.Init([this](const RespawnEvent& aEvent)
		{
			ResetScene();
			std::cout << "Reset enemy manager, why does this happen twice??" << std::endl;
		});
	myRespawnEvent.Enable();
}

void EnemyManager::Update(const float aDeltaTime)
{
	Component::Update(aDeltaTime);
}

bool EnemyManager::Load([[maybe_unused]] const nlohmann::json& someData)
{
	return true;
}

const std::vector<EntityHandle>* EnemyManager::GetTotalEnemiesInScene() const
{
	return &myTotalEnemies;
}
