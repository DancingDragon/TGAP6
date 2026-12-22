#pragma once
#include <Scene/Component.h>
#include <Scene/ComponentPool.h>
#include <format>
#include <Components/Actor/BaseStats.h>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Scene/Entity.h>


struct HurtBoxDesc
{
	float Damage = 0;
	bool IsDPS = false;
	CollisionLayer Layer;
	uint64_t CollidesWith;
	float Duration;
	CommonUtilities::Vector3f Position;
	CommonUtilities::Vector3f Scale;
	CommonUtilities::Quaternion Rotation;
};

class HurtBox :public Component
{
public:
	HurtBox() = default;

	void Init() override;

	bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; };

	void Update(const float aDeltaTime) override;
	void Destroy() { GetEntity()->Destroy(); }

	void SetDuration(float aDuration) { myTimer = aDuration; myIsTimed = myTimer > 0.01; }
	void SetIsDPS(bool aStatus) { myIsDps = aStatus; }

	void SetDamage(float someDamage) { myDamage = someDamage; }
	float GetDamage() const { return myDamage; }

	void SetPosition(const CommonUtilities::Vector3f& aNewTransform);
	void Scale(const CommonUtilities::Vector3f& aScale);
	void SetLayer(const CollisionLayer& aLayer) { myLayer = aLayer; }

	void BeginSensorEvent(const SensorEvent& aEvent) override;
	void EndSensorEvent(const SensorEvent& aEvent) override;


private:
	float myDamage;
	float myTimer;
	bool myIsDps;
	bool myIsTimed = false;
	CollisionLayer myLayer;
};

ComponentHandle<HurtBox> SpawnHurtbox(Scene& inoutScene, const HurtBoxDesc& aHurtDesc);
