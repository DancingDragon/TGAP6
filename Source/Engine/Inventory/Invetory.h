#pragma once
#include "InventorySlot.h"

class PlayerStats;
class Inventory
{
public:
	Inventory(int aInventorySlotNumbers = 20, int aActiveEquipmentSlotsNumber = 3);

	void MoveItem(int fromIndex, int toIndex);
	void RemoveItem(int fromIndex);
	bool AddItem(std::shared_ptr<Item> newItem, int amount);

	bool EquipItem(int inventoryIndex, int activeSlotIndex);
	bool UnequipItem(int activeSlotIndex, int targetInventoryIndex);
	bool RemoveFromActiveSlot(int activeSlotIndex);

	void RefreshPlayerStats();
	void SetPlayerStats(PlayerStats* aPlayerStats) { myPlayerStats = aPlayerStats; }

	std::vector<SpriteInstanceData> GenerateUISprites();
	const std::vector<InventorySlot> GetInventorySlots() const;
	std::vector<ActiveInventorySlots>& GetActiveEquipmentInventorySlots() { return activeSlots; }

private:
	PlayerStats* myPlayerStats;
	std::vector<InventorySlot> slots;
	std::vector<ActiveInventorySlots> activeSlots;
};