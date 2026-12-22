#include "Engine.pch.h"
#include "Invetory.h"
#include <iostream>
#include <Engine/Engine.h>
#include <Engine/ResourceSystem/AssetLibrary.h>
#include <Components/Actor/Player/PlayerStats.h>

Inventory::Inventory(int aInventorySlotNumbers, int aActiveEquipmentSlotsNumber)
	: myPlayerStats(nullptr)
{
	slots.resize(aInventorySlotNumbers);
	activeSlots.resize(aActiveEquipmentSlotsNumber);
}

void Inventory::MoveItem(int fromIndex, int toIndex)
{
	if (fromIndex < 0 || fromIndex >= slots.size() || toIndex < 0 || toIndex >= slots.size())
	{
		return;
	}

	std::swap(slots[fromIndex], slots[toIndex]);
}

void Inventory::RemoveItem(int fromIndex)
{
	if (fromIndex < 0 || fromIndex >= slots.size())
	{
		return;
	}

	slots[fromIndex].ClearSlot();
}

bool Inventory::AddItem(std::shared_ptr<Item> newItem, int amount)
{
	for (auto& slot : slots)
	{
		if (slot.IsEmpty())
		{
			slot.item = newItem;
			slot.quantity = amount;

			std::cout << "Added " << amount << "x " << newItem->itemName << "!" << std::endl;
			return true;
		}
	}
	std::cout << "Inventory is Full!";
	return false;
}

bool Inventory::EquipItem(int inventoryIndex, int activeSlotIndex)
{
	if (inventoryIndex < 0 || inventoryIndex >= slots.size() ||
		activeSlotIndex < 0 || activeSlotIndex >= activeSlots.size())
	{
		return false;
	}

	auto& sourceSlot = slots[inventoryIndex];
	auto& targetActiveSlot = activeSlots[activeSlotIndex];

	if (slots[inventoryIndex].IsEmpty())
	{
		return false;
	}

	if (!targetActiveSlot.CanBeEquippedToSlot(sourceSlot.item->itemType))
	{
		std::cout << "Equip Failed: Item type does not match active slot requirements." << std::endl;
		return false;
	}

	std::shared_ptr<Item> tempItem = activeSlots[activeSlotIndex].item;
	int tempQty = activeSlots[activeSlotIndex].quantity;

	activeSlots[activeSlotIndex].item = slots[inventoryIndex].item;
	activeSlots[activeSlotIndex].quantity = slots[inventoryIndex].quantity;

	slots[inventoryIndex].item = tempItem;
	slots[inventoryIndex].quantity = tempQty;

	std::cout << "Moved active slot " << slots[inventoryIndex].item << " to inventory slot " << activeSlots[activeSlotIndex].item << std::endl;

	auto& itemToPrint = activeSlots[activeSlotIndex].item;

	if (itemToPrint && !itemToPrint->modifiers.empty())
	{
		std::cout << "New Stats for " << itemToPrint->itemName << ":" << std::endl;
		for (const auto& mod : itemToPrint->modifiers)
		{
			std::cout << " - Stat Type: " << static_cast<int>(mod.type)
				<< " | Value: " << mod.value << std::endl;
		}
	}
	else
	{
		std::cout << "Slot is empty or has no modifiers." << std::endl;
	}


	RefreshPlayerStats();
	return true;
}

bool Inventory::UnequipItem(int activeSlotIndex, int targetInventoryIndex)
{
	if (activeSlotIndex < 0 || activeSlotIndex >= activeSlots.size() ||
		targetInventoryIndex < 0 || targetInventoryIndex >= slots.size())
	{
		return false;
	}

	if (activeSlots[activeSlotIndex].IsEmpty())
	{
		return false;
	}

	if (!slots[targetInventoryIndex].IsEmpty())
	{
		std::cout << "Target inventory slot is occupied!" << std::endl;
		return false;
	}

	slots[targetInventoryIndex].item = activeSlots[activeSlotIndex].item;
	slots[targetInventoryIndex].quantity = activeSlots[activeSlotIndex].quantity;

	activeSlots[activeSlotIndex].ClearSlot();

	std::cout << "Moved active slot " << activeSlots[activeSlotIndex].item << " to inventory slot " << slots[targetInventoryIndex].item << std::endl;

	RefreshPlayerStats();
	return true;
}

bool Inventory::RemoveFromActiveSlot(int activeSlotIndex)
{
	if (activeSlotIndex < 0 || activeSlotIndex >= activeSlots.size())
	{
		return false;
	}

	activeSlots[activeSlotIndex].ClearSlot();
	//TODO is this correct? was missing return statement.
	return true;
}

void Inventory::RefreshPlayerStats()
{
	if (!myPlayerStats)
	{
		return;
	}

	myPlayerStats->Reset();

	for (const auto& slot : activeSlots)
	{
		if (!slot.IsEmpty())
		{
			for (const auto& modifier : slot.item->modifiers)
			{
				myPlayerStats->ApplyStatModifier(modifier.type, static_cast<float>(modifier.value));
			}
		}
	}
}

std::vector<SpriteInstanceData> Inventory::GenerateUISprites()
{
	std::vector<SpriteInstanceData> uiSprites;

    for (size_t i = 0; i < slots.size(); ++i) 
	{
        if (!slots[i].IsEmpty()) 
		{
            SpriteInstanceData slotSprite;
            slotSprite.Name = slots[i].item->itemName;
			slotSprite.Material = slots[i].item->materialInstance;

	        float xOffset = (i % 5) * 64.0f; 
            float yOffset = (i / 5) * 64.0f;
            slotSprite.Position = { xOffset, yOffset };

            uiSprites.push_back(slotSprite);
        }
    }
    return uiSprites;
}

const std::vector<InventorySlot> Inventory::GetInventorySlots() const
{
	return slots;
}