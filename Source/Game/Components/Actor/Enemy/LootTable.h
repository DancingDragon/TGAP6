#pragma once
#include <array>
#include <vector>
#include <Scene/Entity.h>


enum class LootRarity
{
	Common,
	Magic,
	Rare,
	Legendary,
	Count
};

class LootTable
{
public:

	Entity* SpawnLoot(Scene& aScene, CommonUtilities::Vector3f aPosition);

private:

	std::array<float,static_cast<size_t>(LootRarity::Count)> myRarityChance;
	std::array<std::vector<int>,static_cast<size_t>(LootRarity::Count)> myRarityTables;
};