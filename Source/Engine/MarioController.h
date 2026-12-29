#pragma once
#include <Scene/Component.h>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Scene/EngineComponents/Animator.h>
#include <memory>
#include <ThirdParty/Box3D/box3d.h>

class MarioController;

class MarioState
{
public:
	MarioState() = default;
	virtual ~MarioState() = default;

	virtual void OnEnter(MarioController& aMarioController, MarioState* aFromState) {};
	virtual std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) = 0;
	virtual void OnExit(MarioController& aMarioController) {};

};

class MarioIdleState : public MarioState
{
public:
	MarioIdleState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
};

class MarioRunState : public MarioState
{
public:
	MarioRunState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
};


class MarioJumpState : public MarioState
{
public:
	MarioJumpState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;

private:
	float myTimer = 0.f;
};

class MarioFallState : public MarioState
{
public:
	MarioFallState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
};

class MarioLandState : public MarioState
{
public:
	MarioLandState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
private:
	float myDuration = 0.2f;
};

class MarioTurnState : public MarioState
{
public:
	MarioTurnState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
private:
	float myDuration = 0.2f;
	CommonUtilities::Vector3f myInitialVelocity;
};

class MarioLoungeState : public MarioState
{
public:
	MarioLoungeState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
	void OnExit(MarioController& aMarioController) override;

private:
	CommonUtilities::Vector3f myInitialVelocity;
};
class MarioSlideState : public MarioState
{
public:
	MarioSlideState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
	void OnExit(MarioController& aMarioController) override;

private:
	CommonUtilities::Vector3f myInitialVelocity;
	float myDuration = 0.2f;
};

struct MarioConfig
{
	float runSpeed = 950.f;
	float accelleration = 1600.f;
	float deaccelleration = 1400.f;
	float turnScale = 0.8f;
	float initialjumpForce = 800.f;
	float jumpmult = 1.7f;
	float additionalJumpTime = 0.420f;
	float riseGravityScale = .75f;
	float fallGravityScale = 4.f;
	float terminalVelocity = -4000.f;
	float aircontrolAccMult = .4f;
	float landDuration = 0.2f;

	float loungeImpulse = 1000.f;
	float slideStopDuration = 0.2f;
	float slideFriction = 0.1f;
	float slideExitBoostThreshold = 10.f;
	float slideExitBoostVelocity = 1000.f;

	//for internal use 
	CommonUtilities::Vector3f movement;
	
	int jumpIndex = 0;
	bool canLounge = true;
	bool grounded = false;
	bool wasGrounded = false;
	b3RayResult groundRayHit;
	b3Vec3 lastMovingGroundVelocity = {};

	void Save() const;
	void Load();
};


class MarioController : public Component
{
public:
	MarioController() : myRB(nullptr), myAnimator(nullptr) {};

	void Start() override;
	void Update(const float aDeltaTime) override;
	bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; }
	
	void DrawConfigWindow();

	bool IsGrounded();

	void Move(float aMultiplier = 1.f);

	Rigidbody* myRB;
	Animator* myAnimator;

	MarioConfig myConfig;
private:

	std::unique_ptr<MarioState> myCurrentState;
};