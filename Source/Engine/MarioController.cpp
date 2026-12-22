#include "Engine.pch.h"
#include "MarioController.h"
#include <Engine.h>
#include <ResourceSystem/AssetLibrary.h>
#include <Scene/Entity.h>
#include <Input.h>
#include <ThirdParty/Box3D/box3d.h>
#include <Engine/Physics/Box3DTranslations.h>
#include <ThirdParty/ImGui/imgui.h>
#include <GameTime.h>

#define BODYID  HandleToId(aMarioController.myRB->bodyHandle)

void MarioController::Start()
{
	myRB = GetEntity()->GetComponent<Rigidbody>();
	myAnimator = GetEntity()->GetComponent<Animator>();
	myCurrentState = std::make_unique<MarioIdleState>();
	myCurrentState->OnEnter(*this, nullptr);
}

void MarioController::Update(const float aDeltaTime)
{
	DrawConfigWindow();
	aDeltaTime;

	std::unique_ptr<MarioState> transitionState = myCurrentState->OnUpdate(*this);
	if (transitionState)
	{
		std::swap(myCurrentState, transitionState);
		myCurrentState->OnEnter(*this, transitionState.get());
	}

}

void MarioController::DrawConfigWindow()
{
	if (ImGui::Begin("Mario Settings"))
	{
		ImGui::Text(typeid(*myCurrentState).name());
		ImGui::DragFloat("Run Speed", &myConfig.runSpeed, 1.f);
		ImGui::DragFloat("Initial Jump Force", &myConfig.initialjumpForce, 1.f);
		ImGui::DragFloat("Additional Jump Force", &myConfig.additionalJumpForce, 0.5f);
		ImGui::DragFloat("Friction", &myConfig.friction, 0.01f);
		ImGui::DragFloat("Air Friction", &myConfig.airFriction, 0.01f);
		ImGui::DragFloat("Gravity Scale", &myConfig.gravityScale, 0.01f);

		ImGui::End();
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
	//if (Input::IsKeyPressed(KeyCode::W))
	//{
	//	return std::make_unique<MarioRunState>();
	//}

	if (Input::IsKeyPressed(KeyCode::V))
	{
		return std::make_unique<MarioJumpState>();
	}

	return nullptr;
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

void MarioJumpState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{

	std::string animName = "Data/Meshes/mario/jump.fbx";
	int jumpNbr = 1;
	if (typeid(*aFromState) == typeid(MarioLandState))
	{
		jumpNbr = 2;
		animName = "Data/Meshes/mario/jump2.fbx";
	}
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>(animName);
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
	
	b3Body_SetGravityScale(BODYID, aMarioController.myConfig.gravityScale);
	b3Body_ApplyLinearImpulseToCenter(BODYID, b3Vec3{ 0,1,0 } * aMarioController.myConfig.initialjumpForce * b3Body_GetMass(BODYID), true);
}

std::unique_ptr<MarioState> MarioJumpState::OnUpdate(MarioController& aMarioController)
{
	if (Input::GetKey(KeyCode::V))
	{
		b3Body_ApplyForceToCenter(BODYID, b3Vec3{ 0,1,0 } * aMarioController.myConfig.additionalJumpForce * b3Body_GetMass(BODYID), true);
		return nullptr;
	}

	return std::make_unique<MarioFallState>();
}


void MarioFallState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
}

std::unique_ptr<MarioState> MarioFallState::OnUpdate(MarioController& aMarioController)
{
	if (b3Body_GetLinearVelocity(BODYID).y == 0)
	{
		return std::make_unique<MarioLandState>();
	}

	return nullptr;
}

void MarioLandState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	//playAnimation
}

std::unique_ptr<MarioState> MarioLandState::OnUpdate(MarioController& aMarioController)
{
	//someframes for input of jump, otherwise go to idle/run.
	return std::make_unique<MarioIdleState>();
}

