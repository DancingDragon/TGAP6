#include "BaseStats.h"

#include <iostream>

BaseStats::~BaseStats() // Maybe use??!?!?!
{
}

void BaseStats::SetMaxHealth(const float aMaxHealth)
{
	myMaxHealth = aMaxHealth;
}

float BaseStats::GetMaxHealth() const
{
	return myMaxHealth;
}

void BaseStats::SetCurrentHealth(const float aHealth)
{
	myCurrentHealth = aHealth;
}

float BaseStats::GetCurrentHealth() const
{
	return myCurrentHealth;
}

void BaseStats::SetDamage(const float aDamage)
{
	myDamage = aDamage;
}

float BaseStats::GetDamage() const
{
	return myDamage;
}

void BaseStats::SetSpeed(const float aSpeed)
{
	mySpeed = aSpeed;
}

float BaseStats::GetSpeed() const
{
	return mySpeed;
}

void BaseStats::TakeDamage(float aDamageValue)
{
	myCurrentHealth -= aDamageValue;

	//std::cout << "Enemy HP: " << myCurrentHealth << std::endl;
	if (myCurrentHealth <= 0.01f)
	{
		//std::cout << "Enemy dead" << std::endl;
		myIsDead = true;
	}
}

void BaseStats::Heal(float aHealValue)
{
	if (myCurrentHealth + aHealValue >= myMaxHealth)
	{
		myCurrentHealth = myMaxHealth;
	}
	else
	{
		myCurrentHealth += aHealValue;
	}
}

void BaseStats::SetDeath(bool aDeath)
{
	myIsDead = aDeath;
}

bool BaseStats::IsDead() const
{
	return myIsDead;
}
