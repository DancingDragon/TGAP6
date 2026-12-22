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

	virtual void OnEnter(MarioController& aMarioController, MarioState* aFromState) = 0;
	virtual std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) = 0;
	virtual void OnExit(MarioController& aMarioController) = 0;
};

class MarioIdleState : public MarioState
{
public:
	MarioIdleState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
	void OnExit(MarioController& aMarioController) override;
};

class MarioRunState : public MarioState
{
public:
	MarioRunState() = default;
	void OnEnter(MarioController& aMarioController, MarioState* aFromState) override;
	std::unique_ptr<MarioState> OnUpdate(MarioController& aMarioController) override;
	void OnExit(MarioController& aMarioController) override;
};


class MarioController : public Component
{
public:
	MarioController() : myRB(nullptr), myAnimator(nullptr) {};

	void Start() override;
	void Update(const float aDeltaTime) override;
	bool Load(const nlohmann::json& someData) override { return true; }


	Rigidbody* myRB;
	Animator* myAnimator;
private:

	std::unique_ptr<MarioState> myCurrentState;
};