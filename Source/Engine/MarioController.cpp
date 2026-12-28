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
	b3MotionLocks locks = {};
	locks.angularX = true;
	locks.angularY = true;
	locks.angularZ = true;
	b3Body_SetMotionLocks(HandleToId(myRB->bodyHandle), locks);
	b3ShapeId shape;
	b3Body_GetShapes(HandleToId(myRB->bodyHandle), &shape, 1);
	b3Shape_SetFriction(shape, 0);
}

void MarioController::Update(const float aDeltaTime)
{
	DrawConfigWindow();
	aDeltaTime;
	auto p = b3Body_GetPosition(HandleToId(myRB->bodyHandle));
	static float x = 0;
	if (x > p.x)
		printf("%.4f", x);
	x = p.x;
	//printf("%.4f %.4f %.4f\n", (double)p.x, (double)p.y, (double)p.z);
	myConfig.movement = { 0.f, 0.f, 0.f };
	if (Input::GetKey(KeyCode::Up))
	{
		myConfig.movement.z += 1;
	}
	if (Input::GetKey(KeyCode::Down))
	{
		myConfig.movement.z -= 1;
	}
	if (Input::GetKey(KeyCode::Left))
	{
		myConfig.movement.x -= 1;
	}
	if (Input::GetKey(KeyCode::Right))
	{
		myConfig.movement.x += 1;
	}
	myConfig.movement.Normalize();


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
		ImGui::SeparatorText("Running");
		ImGui::DragFloat("Run Speed", &myConfig.runSpeed, 1.f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Accelleration", &myConfig.accelleration, 1.f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Deaccelleration", &myConfig.deaccelleration, 1.f, 0, std::numeric_limits<float>::max());

		ImGui::SeparatorText("Jumping");
		ImGui::DragFloat("Initial Jump Impluse", &myConfig.initialjumpForce, 1.f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Additional Jump Force", &myConfig.additionalJumpForce, 0.5f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Additional Jump Time", &myConfig.additionalJumpTime, 0.01f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Rise Gravity Scale", &myConfig.riseGravityScale, 0.01f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Fall Gravity Scale", &myConfig.fallGravityScale, 0.01f, 0, std::numeric_limits<float>::max());
		ImGui::DragFloat("Terminal Fall Velocity", &myConfig.terminalVelocity, 0.5f, -std::numeric_limits<float>::max(), 0);
		ImGui::DragFloat("AirControl AccellerationMult", &myConfig.aircontrolAccMult, 0.1f, 0, std::numeric_limits<float>::max());

		ImGui::End();
	}

}

void MarioController::Move(bool aAirborneStatus)
{
	// wishDir: camera-relative, normalized, y = 0. stick: 0..1
	
	Vector3f move;
	float upAxis = 0;
	if (Input::GetKey(KeyCode::W))
	{
		move.z += 1;
	}
	if (Input::GetKey(KeyCode::S))
	{
		move.z -= 1;
	}
	if (Input::GetKey(KeyCode::A))
	{
		move.x -= 1;
	}
	if (Input::GetKey(KeyCode::D))
	{
		move.x += 1;
	}
	myConfig.movement = move;

	CommonUtilities::Vector3f wishDir = move.GetNormalized(); //TODO replace with inputdir
	float stick = wishDir.LengthSqr() > 0;//TODO replace with inputmagnitude? built in?
	wishDir *= stick; 
	b3Vec3 currentVelocity = b3Body_GetLinearVelocity(HandleToId(myRB->bodyHandle));
	//if (stick)
	//	GetEntity()->GetComponent<Geometry>()->transform.myRotation= CommonUtilities::Quaternion::FromDirection(wishDir);


	float dx = wishDir.x * myConfig.runSpeed - currentVelocity.x;
	float dz = wishDir.z * myConfig.runSpeed - currentVelocity.z;
	float forcelength = sqrt(dx * dx + dz * dz);

	float rate = stick > 0.f ? myConfig.accelleration : myConfig.deaccelleration;
	if (!aAirborneStatus) rate *= myConfig.aircontrolAccMult;

	float maxForce = rate * Time::GetFixedDeltaTime();
	if (forcelength > maxForce) { dx *= maxForce / forcelength; dz *= maxForce / forcelength; }

	currentVelocity.x += dx;
	currentVelocity.z += dz;
	b3Body_SetLinearVelocity(HandleToId(myRB->bodyHandle), currentVelocity);
}

void MarioIdleState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/wait.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
}

std::unique_ptr<MarioState> MarioIdleState::OnUpdate(MarioController& aMarioController)
{
	if (Input::IsKeyPressed(KeyCode::W) || Input::IsKeyPressed(KeyCode::A) || Input::IsKeyPressed(KeyCode::S) || Input::IsKeyPressed(KeyCode::D))
	{
		return std::make_unique<MarioRunState>();
	}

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
	aMarioController.Move(false);
	if (Input::GetKey(KeyCode::V))
		return std::make_unique<MarioJumpState>();

	if (aMarioController.myConfig.movement.LengthSqr() == 0 && b3LengthSquared(b3Body_GetLinearVelocity(BODYID)) == 0)
		return std::make_unique<MarioIdleState>();
	return nullptr;
}

void MarioJumpState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{

	std::string animName = "Data/Meshes/mario/jump.fbx";
	int jumpNbr = 1;
	myTimer = aMarioController.myConfig.additionalJumpTime;
	if (typeid(*aFromState) == typeid(MarioLandState))
	{
		jumpNbr = 2;
		animName = "Data/Meshes/mario/jump2.fbx";
	}
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>(animName);
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
	
	b3Body_SetGravityScale(BODYID, aMarioController.myConfig.riseGravityScale);
	b3Body_ApplyLinearImpulseToCenter(BODYID, b3Vec3{ 0,1,0 } * aMarioController.myConfig.initialjumpForce * b3Body_GetMass(BODYID), true);
}

std::unique_ptr<MarioState> MarioJumpState::OnUpdate(MarioController& aMarioController)
{
	if (Input::GetKey(KeyCode::V) && myTimer > 0.f)
	{
		b3Body_ApplyForceToCenter(BODYID, b3Vec3{ 0,1,0 } * aMarioController.myConfig.additionalJumpForce * b3Body_GetMass(BODYID), true);
		myTimer -= Time::GetDeltaTime();
		return nullptr;
	}
	else if (b3Body_GetLinearVelocity(BODYID).y > 0)
		return nullptr;
	return std::make_unique<MarioFallState>();
}


void MarioFallState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	b3Body_SetGravityScale(BODYID, aMarioController.myConfig.fallGravityScale);

}

std::unique_ptr<MarioState> MarioFallState::OnUpdate(MarioController& aMarioController)
{
	if (b3Body_GetLinearVelocity(BODYID).y == 0)
	{
		return std::make_unique<MarioLandState>();
	}
	b3Vec3 velocity = b3Body_GetLinearVelocity(BODYID);
	velocity.y = b3ClampFloat(velocity.y, aMarioController.myConfig.terminalVelocity, velocity.y);
	b3Body_SetLinearVelocity(BODYID, velocity);
	return nullptr;
}

void MarioLandState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	//playAnimation
}

std::unique_ptr<MarioState> MarioLandState::OnUpdate(MarioController& aMarioController)
{
	//someframes for input of jump, otherwise go to idle/run.
	if (aMarioController.myConfig.movement.LengthSqr() > 0)
		return std::make_unique<MarioRunState>();
		
	return std::make_unique<MarioIdleState>();
}

