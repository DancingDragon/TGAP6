#pragma once
#include "Components/Actor/BaseStats.h"
#include <Events.h>
#include <Events/EventBus.hpp>
#include <Inventory/Item.h>

class PlayerStats : public BaseStats
{
public:
	~PlayerStats() override;
	void Init() override;
	void DrawGizmos() override;
	void ApplyStatModifier(eStatType aType, float aValue);
	bool Load(const nlohmann::json& someData) override;
	void Update(const float aDeltaTime) override;
	void TakeDamage(float aDamageValue) override;
	void Upgrade(float aHealthBonus, float aDamageBonus, float aSpeedBonus);
	void Reset();
	void Save();

private:
	std::filesystem::path myFilePath;
	nlohmann::json myData;
	float myInvulTime;
	EventBusBinding<RespawnEvent> myRespawnEvent;
	float myMaxMana, myCurrentMana;
};