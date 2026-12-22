#pragma once
#include <CommonUtilities.h>
#include "Scene/Component.h"
#include "Scene/ComponentPool.h"

struct EntityHandle;
class NavMeshActor;
struct NavMeshNode;
struct PathFollowingSettings
{
	float PathWidth;
	float FutureTargetOffset;
	float DistanceToEnd;
};

struct PathFollowingData
{
	CommonUtilities::Vector3f CurrentSegmentStartPos;
	CommonUtilities::Vector3f CurrentSegmentEndPos;

	CommonUtilities::Vector3f NormalPos;
	CommonUtilities::Vector3f FutureTarget;

	std::vector<CommonUtilities::Vector3f> Path;
	unsigned CurrentIndex = 1;

	bool ShouldSteer = false;
	bool ReachedEnd = false;
};

struct SeparationSettings
{
	float myDetectionRange;
	const std::vector<EntityHandle>* myCoStars;
};

class Controller;
enum class eControllerType;
class NavMesh;

struct ActorDescription
{
	float MaxSpeed;
	float MaxForce;
	std::vector<Controller*> Controllers;
	float SlowDownDistance = 0;
};

struct ControllerWeightPair
{
	Controller* Controller;
	float Weight = 10;
};

class NavMeshActor : public Component
{
public:
	NavMeshActor() {};
	~NavMeshActor() override;
	void Init() override;
	void Update(const float aDeltaTime) override;
	bool Load(const nlohmann::json& someData) override;

	void AddController(Controller* aController);

	void StopMovement();
	void CancelPath();
	void SetVelocity(const CommonUtilities::Vector3f& aVelocity);

	void SetWeight(const eControllerType aType, const float aWeight);
	float GetWeight(const eControllerType aType);
	Controller* GetController(const eControllerType aType);

	void SetTarget(const CommonUtilities::Vector3f& aTarget);
	const CommonUtilities::Vector3f GetTarget() const;

	const CommonUtilities::Vector3f GetVelocity() const;
	const float GetMaxSpeed() const;
	const float GetMaxForce() const;

	PathFollowingSettings myPathSettings;
	PathFollowingData myPathData;

	SeparationSettings mySeparationSettings;

	NavMeshNode* myLastNode = nullptr;
protected:
	CommonUtilities::Vector3f CompoundDesired();
	CommonUtilities::Vector3f CompoundForce();
	void Limit(const float aMax, CommonUtilities::Vector3f& aOutVector);

	bool CheckController(const eControllerType aType);

	const NavMesh* myNavmesh;

	std::unordered_map<eControllerType, ControllerWeightPair> myControllers;

	CommonUtilities::Vector3f myVelocity;
	CommonUtilities::Vector3f myAcceleration;
	float myMaxSpeed;
	float myMaxForce;
	float myMass;


	CommonUtilities::Vector3f myTarget;
};

