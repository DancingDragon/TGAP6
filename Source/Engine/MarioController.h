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
	float additionalJumpForce = 10.f;
	float friction = 0.f;
	float airFriction = 0.f;
	float gravityScale = 1.f;
};


class MarioController : public Component
{
public:
	MarioController() : myRB(nullptr), myAnimator(nullptr) {};

	void Start() override;
	void Update(const float aDeltaTime) override;
	bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; }
	
	void DrawConfigWindow();

	Rigidbody* myRB;
	Animator* myAnimator;

	MarioConfig myConfig;
private:

	std::unique_ptr<MarioState> myCurrentState;
};