#pragma once
#include <vector>
#include "Physics/PhysicsCommon.h"
#include <Scene/Component.h>
 

enum CollisionLayer : uint64_t
{
	None = 0,
	Player = 2,
	PlayerProjectile = 4,
	Enemy = 8,
	EnemyAttack = 16,
	Loot = 64,
	TriggerBox = 128,
	HurtBoxes = 256,
	All = -1

};

struct Rigidbody : public Component
{
	~Rigidbody();

	BodyHandle bodyHandle;
	std::vector<ShapeHandle> shapes;
	bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; };

	void SetActive(bool aStatus) override;
};