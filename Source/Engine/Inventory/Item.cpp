#include "Engine.pch.h"
#include "Item.h"
#include <Engine/ResourceSystem/AssetLibrary.h>

std::shared_ptr<Item> Item::CreateItem(eItemType aItemType, std::shared_ptr<MaterialInterface>& aMasterMaterial, const char* itemName, const char* itemDescription, const char* aTexturePath)
{
	std::shared_ptr<Material> material = std::make_shared<Material>();
	std::shared_ptr<MaterialInterface> itemMaterialInstance = MaterialInstance::Create(itemName, aMasterMaterial);
	itemMaterialInstance->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>(aTexturePath));
	std::shared_ptr<Item> item = std::make_shared<Item>(aItemType, itemMaterialInstance, itemName, itemDescription);
	return item;
}
