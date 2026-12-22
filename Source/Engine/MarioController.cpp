#include "Engine.pch.h"
#include "MarioController.h"
#include <Engine.h>
#include <ResourceSystem/AssetLibrary.h>
#include <Scene/Entity.h>
#include <Input.h>
#include <ThirdParty/Box3D/box3d.h>
#include <Engine/Physics/Box3DTranslations.h>


void MarioController::Start()
{
	myRB = GetEntity()->GetComponent<Rigidbody>();
	myAnimator = GetEntity()->GetComponent<Animator>();
	myCurrentState = std::make_unique<MarioIdleState>();
	myCurrentState->OnEnter(*this, nullptr);
}

void MarioController::Update(const float aDeltaTime)
{
	std::unique_ptr<MarioState> transitionState = myCurrentState->OnUpdate(*this);
	if (transitionState)
	{
		std::swap(myCurrentState, transitionState);
		myCurrentState->OnEnter(*this, transitionState.get());
	}
}

void MarioIdleState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/wait.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
}

std::unique_ptr<MarioState> MarioIdleState::OnUpdate(MarioController& aMarioController)
{
	if (Input::IsKeyPressed(KeyCode::W))
	{
		return std::make_unique<MarioRunState>();
	}
	return nullptr;
}

void MarioIdleState::OnExit(MarioController& aMarioController)
{
}

void MarioRunState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/run.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
}

std::unique_ptr<MarioState> MarioRunState::OnUpdate(MarioController& aMarioController)
{
	return nullptr;
}

void MarioRunState::OnExit(MarioController& aMarioController)
{
}
