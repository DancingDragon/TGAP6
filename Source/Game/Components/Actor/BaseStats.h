#pragma once
#include "Scene/Component.h"

class BaseStats : public Component
{
public:
	BaseStats() = default;
	~BaseStats() override;

	void SetMaxHealth(float aMaxHealth);
	float GetMaxHealth() const;

	void SetCurrentHealth(float aHealth);
	float GetCurrentHealth() const;

	void SetDamage(float aDamage);
	float GetDamage() const;

	void SetSpeed(float aSpeed);
	float GetSpeed() const;

	virtual void TakeDamage(float aDamageValue);
	virtual void Heal(float aHealValue);

	void SetDeath(bool aDeath);
	bool IsDead() const;

	virtual bool Load([[maybe_unused]] const nlohmann::json& someData) { return false; };

protected:
	float myMaxHealth, myCurrentHealth;
	float myDamage;
	float mySpeed;
	bool myIsDead;
};

