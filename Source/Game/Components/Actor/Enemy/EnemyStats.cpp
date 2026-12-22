#include "EnemyStats.h"

#include "../Player/PlayerStats.h"
#include "Scene/Entity.h"


EnemyStats::~EnemyStats()
{
}

void EnemyStats::Init()
{
	BaseStats::Init();
}

void EnemyStats::Start()
{
	PlayerStats* playerStats = nullptr;


	float maxHealth = 1;
	float damage = 1;

	ComponentPool<PlayerStats>& pool = GetEntity()->GetScene()->GetComponents<PlayerStats>();

	// TODO: Compiler warning, unreachable code, how?
	for (PlayerStats* stats : pool)
	{
		playerStats = stats;
		maxHealth = playerStats->GetMaxHealth();
		damage = playerStats->GetDamage();
		break;
	}

	myMaxHealth = maxHealth * myEnemiesData["MaxHealth"].get<float>();
	myCurrentHealth = myMaxHealth;

	myDamage = damage * myEnemiesData["Damage"].get<float>();
	mySpeed = myEnemiesData["Speed"].get<float>();

	myIsDead = false;
}

void EnemyStats::DrawGizmos()
{
	BaseStats::DrawGizmos();
}

bool EnemyStats::Load(const nlohmann::json& someData)
{
	myEnemiesData = someData["Custom"];

	myVisionRange = myEnemiesData.contains("VisionRange") ? myEnemiesData["VisionRange"].get<float>() : 175.f;
	myAttackRange = myEnemiesData.contains("AttackRange") ? myEnemiesData["AttackRange"].get<float>() : 100.f;

	myAttackHitbox.x = myEnemiesData.contains("AttackHitbox") ? myEnemiesData["AttackHitbox"]["x"].get<float>() : 100.f;
	myAttackHitbox.y = myEnemiesData.contains("AttackHitbox") ? myEnemiesData["AttackHitbox"]["y"].get<float>() : 100.f;
	myAttackHitbox.z = myEnemiesData.contains("AttackHitbox") ? myEnemiesData["AttackHitbox"]["z"].get<float>() : 100.f;

	//std::cout << myEnemyType << std::endl;
	return true;
}

EnemyType EnemyStats::GetEnemyType()
{
	return myEnemyType;
}

float EnemyStats::GetVisionRange() const
{
	return myVisionRange;
}

void EnemyStats::SetVisionRange(const float aVisionRange)
{
	this->myVisionRange = aVisionRange;
}

float EnemyStats::GetAttackRange() const
{
	return myAttackRange;
}

void EnemyStats::SetAttackRange(const float anAttackRange)
{
	myAttackRange = anAttackRange;
}

CommonUtilities::Vector3f EnemyStats::GetAttackHitbox() const
{
	return myAttackHitbox;
}

void EnemyStats::SetAttackHitbox(const CommonUtilities::Vector3f anAttackHitbox)
{
	this->myAttackHitbox = anAttackHitbox;
}
