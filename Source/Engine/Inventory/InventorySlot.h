#pragma once
#include "Item.h"
#include <memory>


class InventorySlot
{
public:
	std::shared_ptr<Item> item = nullptr;
	int quantity = 0;

	InventorySlot() = default;

	bool IsEmpty() const { return item == nullptr; }
	void ClearSlot()
	{
		item = nullptr;
		quantity = 0;
	}
};

class ActiveInventorySlots
{
public:
	std::shared_ptr<Item> item = nullptr;
	eItemType equippableType = eItemType::Unknown;
	int quantity = 0;

	ActiveInventorySlots() = default;

	void SetEquippableItemType(eItemType equippableItemType)
	{
		equippableType = equippableItemType;
	}

	bool CanBeEquippedToSlot(eItemType itemTryingToBeEquipped) const
	{
		return equippableType == itemTryingToBeEquipped;
	}

	std::vector<eStatModifier> GetItemModifiers() { return item.get()->modifiers; }

	bool IsEmpty() const { return item == nullptr; }
	void ClearSlot()
	{
		item = nullptr;
		quantity = 0;
	}
};

//class HealthInventorySlot
//{
//public:
//	std::shared_ptr<Item> item = nullptr;
//	int quantity = 0;
//
//	HealthInventorySlot() = default;
//	std::vector<eStatModifier> GetHealing() { return item.get()->modifiers; }
//
//};