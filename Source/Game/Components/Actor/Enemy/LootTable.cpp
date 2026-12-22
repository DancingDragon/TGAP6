#include "LootTable.h"
#include <CommonUtilities/RandomUtil.h>
#include <Components/PickUp.h>
#include <Scene/EngineComponents/Geometry.h>
#include <ResourceSystem/AssetLibrary.h>
#include <Engine.h>
using namespace CommonUtilities;

Entity* LootTable::SpawnLoot(Scene& aScene, Vector3f aPosition)
{
	int itemId = -1;
	for (size_t i = static_cast<size_t>(LootRarity::Count)-1; i > 0 ; i--)
	{
		if (Random::GetRandomValue() < myRarityChance[i])
		{
			size_t randomIndex = Random::GetRandomIntRange(size_t(0), myRarityTables[i].size() - 1);
			itemId = myRarityTables[i][randomIndex];
			break; //we got it
		}		
	}

	if(itemId < 0)
	{ 
		return nullptr;
	}

	//turn itemId to a actual item;



	//spawn the drop in the world
	auto drop = aScene.CreateEntity("");
	drop->GetTransform()->myPosition = aPosition;
	drop->AddComponent<PickUp>();
	//add the stats to pickup

	Geometry* geometry = drop->AddComponent<Geometry>().Get();
	geometry->mesh = Engine::assetLibrary->GetAsset<Mesh>("");
	geometry->AddMaterial(0, Engine::assetLibrary->GetAsset<Material>(""));
	
	return drop.Get();
}
