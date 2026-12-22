#include "PlayerStats.h"

#include "Components/Actor/Player/PlayerController.h"
#include "Scene/Entity.h"

#include <Config/Config.h>
#include <filesystem>
#include <fstream>
#include <Events.h>

PlayerStats::~PlayerStats()
{
}

void PlayerStats::Init()
{
	BaseStats::Init();
	myFilePath = "Exported/PlayerStats.json";
	myMaxHealth = 100;
	myCurrentHealth = 100;
	myDamage = 10;
	mySpeed = 100;
	myInvulTime = 0;
	myIsDead = false;
	myRespawnEvent.Init([this](const RespawnEvent& aEvent)
		{
			myInvulTime = 2.f;
		});
	myRespawnEvent.Enable();
}

void PlayerStats::DrawGizmos()
{
	BaseStats::DrawGizmos();
}

void PlayerStats::ApplyStatModifier(eStatType aType, float aValue)
{
	switch (aType)
	{
	case eStatType::Health:
		myMaxHealth += aValue;
		myCurrentHealth += aValue;
		break;
	case eStatType::Attack:
		myDamage += aValue;
		break;
	}
}

bool PlayerStats::Load(const nlohmann::json& someData)
{
	std::string pathString = Config::ResolveDataPath(myFilePath).string();
	std::filesystem::path dataPath = pathString;
	static bool isDone = false;

	
	if (isDone && std::filesystem::exists(dataPath))
	{
		std::ifstream file(dataPath, std::ios::in);
		assert(file);
		file >> myData;

		file.close();
	}
	else
	{
		Save();
		isDone = true;
	}
	if (myData["LatestVersion"].get<bool>())
	{
		myMaxHealth = myData["MaxHealth"].get<float>();
		myCurrentHealth = myMaxHealth;
		myMaxMana = myData["MaxMana"].get<float>();
		myCurrentMana = myMaxMana;

		myDamage = myData["Damage"].get<float>();
		mySpeed = myData["Speed"].get<float>();
	}
	else
	{
		nlohmann::json custom = someData["Custom"];

		myMaxHealth = custom["MaxHealth"].get<float>();
		myCurrentHealth = myMaxHealth;

		//myMaxMana = custom["MaxMana"].get<float>();
		//myCurrentMana = myMaxMana;

		myDamage = custom["Damage"].get<float>();
		mySpeed = custom["Speed"].get<float>();

		myIsDead = false;
		Save();
	}
	return true;
}
#include <iostream>
void PlayerStats::Update(const float aDeltaTime)
{
	myInvulTime -= aDeltaTime;
}
#include <Scene/EngineComponents/AnimationController.h>
void PlayerStats::TakeDamage(float aDamageValue)
{
	if (myCurrentHealth < 0 || myInvulTime > 0)
		return;
	BaseStats::TakeDamage(aDamageValue);

	if (myIsDead)
	{
		GetEntity()->GetComponentHandle<PlayerController>()->AddAction(new DeathAction());

	}
	else
	{
		//GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoHurt");

	}
}

void PlayerStats::Upgrade(float aHealthBonus, float aDamageBonus, float aSpeedBonus)
{
	myMaxHealth += aHealthBonus;
	myDamage += aDamageBonus;
	mySpeed += aSpeedBonus;
	Save();
}

void PlayerStats::Reset()
{
	myMaxHealth = 100.0f; 
	myCurrentHealth = (std::min)(myCurrentHealth, myMaxHealth);
	myDamage = 10.0f;
}

void PlayerStats::Save()
{
	std::string pathString = Config::ResolveDataPath(myFilePath).string();
	std::filesystem::path dataPath = pathString;
	{
		std::ofstream file(dataPath, std::ios::out | std::ios::trunc);
		assert(file);


		myData =
		{
			{"MaxHealth", myMaxHealth},
			{"CurrentHealth", myCurrentHealth},
			{"MaxMana", myMaxMana},
			{"CurrentMana", myCurrentMana},
			{"Damage", myDamage },
			{"Speed", mySpeed},
			{"LatestVersion", true}
		};

		file << myData;
		file.close();
	}
}