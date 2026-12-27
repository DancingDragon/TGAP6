#pragma once
#include <Scene/Component.h>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Scene/EngineComponents/Animator.h>
#include <memory>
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
};

class MarioTurnState : public MarioState
{
public:
	MarioTurnState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
};


struct MarioConfig
{
	float runSpeed = 100.f;
	float initialjumpForce = 100.f;
	float additionalJumpForce = 0.f;
	float additionalJumpTime = 0.4f;
	float riseGravityScale = 1.f;
	float fallGravityScale = 1.f;
	float terminalVelocity = -5.f;
	float accelleration = 1.f;
	float deaccelleration = 1.f;
	float aircontrolAccMult = 1.f;


	float friction = 0.f;
	CommonUtilities::Vector3f movement;
};


class MarioController : public Component
{
public:
	MarioController() : myRB(nullptr), myAnimator(nullptr) {};

	void Start() override;
	void Update(const float aDeltaTime) override;
	bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; }
	
	void DrawConfigWindow();

	void Move(bool aAirborneStatus);

	Rigidbody* myRB;
	Animator* myAnimator;

	MarioConfig myConfig;
private:

	std::unique_ptr<MarioState> myCurrentState;
};