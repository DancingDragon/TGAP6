#pragma once
#include "Components/Actor/BaseStats.h"
#include <iostream>

enum EnemyType
{
	Crab,
	SeaMutate,
	SeaCultist,
	CreaterMutate,

	COUNT
};

class EnemyStats : public BaseStats
{
public:

	~EnemyStats() override;
	void Init() override;
	void Start() override;
	void DrawGizmos() override;
	bool Load(const nlohmann::json& someData) override;
	EnemyType GetEnemyType();

	[[nodiscard]] float GetVisionRange() const;
	void SetVisionRange(const float aVisionRange);
	[[nodiscard]] float GetAttackRange() const;
	void SetAttackRange(const float anAttackRange);

private:
	float myVisionRange;
	float myAttackRange;

	CommonUtilities::Vector3f myAttackHitbox;

public:
	[[nodiscard]] CommonUtilities::Vector3f GetAttackHitbox() const;
	void SetAttackHitbox(const CommonUtilities::Vector3f anAttackHitbox);

private:
	nlohmann::json myEnemiesData;
	EnemyType myEnemyType;
};
