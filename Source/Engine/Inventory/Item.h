#pragma once
#include <vector>
#include <Renderer/UI/UILoader.h>

//Temp
enum class eItemType
{
	Harpoon,
	Amulet,
	Talisman,
	HealthPotion,
	Unknown
};

enum class eStatType
{
	Health,
	Attack,
	Defense
};

struct eStatModifier
{
	eStatType type;
	int value;
};

class Item
{
public:
	std::string itemName;
	std::string description;
	std::shared_ptr<MaterialInterface> materialInstance; 
	int possibleStackAmount;

	eItemType itemType;
	std::vector<eStatModifier> modifiers;

	Item() = default;

	Item(eItemType aItemType, const std::shared_ptr<MaterialInterface>& aMaterialInstance, const char* name, const char* desc, const int aStackAmount = 1)
		: itemName(name), description(desc), materialInstance(aMaterialInstance), possibleStackAmount(aStackAmount), itemType(aItemType) {}

	void AddModifier(eStatType type, int value)
	{
		modifiers.push_back({ type, value });
	}

	static std::shared_ptr<Item> CreateItem(eItemType aItemType, std::shared_ptr<MaterialInterface>& aMasterMaterial, const char* itemName, const char* itemDescription, const char* aTexturePath);

};

