#include "Engine.pch.h"
#include "MarioController.h"
#include <Engine.h>
#include <ResourceSystem/AssetLibrary.h>
#include <Scene/Entity.h>
#include <Input.h>
#include <Engine/Physics/Box3DTranslations.h>
#include <ThirdParty/ImGui/imgui.h>
#include <GameTime.h>
#include <fstream>

#define BODYID  HandleToId(aMarioController.myRB->bodyHandle)
#define playerBit (1ull << 1)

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
	b3Filter filter = b3Shape_GetFilter(shape);
	filter.categoryBits = playerBit;
	b3Shape_SetFilter(shape, filter, true);
	b3Shape_SetFriction(shape, 0);
}

void MarioController::Update(const float aDeltaTime)
{
	DrawConfigWindow();
	aDeltaTime;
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
		myCurrentState->OnExit(*this);
		std::swap(myCurrentState, transitionState);
		myCurrentState->OnEnter(*this, transitionState.get());
	}

}


void MarioController::DrawConfigWindow()
{
	if (ImGui::Begin("Mario Settings"))
	{
		ImGui::Text(typeid(*myCurrentState).name());
		ImGui::Separator();
		if (ImGui::CollapsingHeader("Running"))
		{
			ImGui::DragFloat("Run Speed", &myConfig.runSpeed, 1.f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("Accelleration", &myConfig.accelleration, 1.f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("Deaccelleration", &myConfig.deaccelleration, 1.f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("TurnScale", &myConfig.turnScale, 0.05f, 0, 1.f);
		}

		ImGui::Separator();
		if (ImGui::CollapsingHeader("Jumping"))
		{
			ImGui::DragFloat("Initial Jump Impluse", &myConfig.initialjumpForce, 1.f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("JumpX Multiplier", &myConfig.jumpmult, 0.5f, 1, std::numeric_limits<float>::max());
			ImGui::DragFloat("Additional Jump Time", &myConfig.additionalJumpTime, 0.01f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("Jump Gravity Scale", &myConfig.riseGravityScale, 0.01f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("Fall Gravity Scale", &myConfig.fallGravityScale, 0.01f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("Terminal Fall Velocity", &myConfig.terminalVelocity, 0.5f, -std::numeric_limits<float>::max(), 0);
			ImGui::DragFloat("AirControl AccellerationMult", &myConfig.aircontrolAccMult, 0.1f, 0, std::numeric_limits<float>::max());

		}
		ImGui::Separator();
		if (ImGui::CollapsingHeader("Slide"))
		{
			ImGui::DragFloat("LoungeImpulse", &myConfig.loungeImpulse, 1.f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("Friction", &myConfig.slideFriction, 0.01f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("EndDuration", &myConfig.slideStopDuration, 0.1f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("ExitBoostThreshold", &myConfig.slideExitBoostThreshold, 1.f, 0, std::numeric_limits<float>::max());
			ImGui::DragFloat("ExitBoostVelocity", &myConfig.slideExitBoostVelocity, 1.f, 0, std::numeric_limits<float>::max());
		}
		ImGui::Separator();

		if (ImGui::CollapsingHeader("Misc"))
		{
			ImGui::DragFloat("Land Duration", &myConfig.landDuration, 0.05f, 0, std::numeric_limits<float>::max());
		}

		ImGui::Separator();
		if (ImGui::Button("Save"))
		{
			myConfig.Save();
		}
		ImGui::SameLine();
		if (ImGui::Button("Load"))
		{
			myConfig.Load();
		}
	}
	ImGui::End();

}

bool MarioController::IsGrounded()
{
	const b3BodyId body = HandleToId(myRB->bodyHandle);

	//TODO maybe fetch this??? maybe be able to read it from shape? its height/2 + radius
	//why is it not height/2+ radius?? feels like just height/2 should be inside capsule??
	const float centerToFeet = 40.f;
	const float grace = 10.f;

	b3Pos origin = b3Body_GetPosition(body);
	const b3Vec3 translation = { 0.f, -(centerToFeet + grace), 0.f };

	b3QueryFilter query = b3DefaultQueryFilter();
	query.maskBits = ~playerBit;

	const b3RayResult hit = b3World_CastRayClosest(b3Body_GetWorld(body), origin, translation, query);
	if (!hit.hit || hit.normal.y < 0.7f)
	{
		myConfig.grounded = false;
		return false;
	}


	myConfig.grounded = true;
	myConfig.groundRayHit = hit;
	return true;
	//return b3Body_GetLinearVelocity(HandleToId(myRB->bodyHandle)).y == 0 && GetEntity()->GetTransform()->GetPosition().y < 100.f;
}

void MarioController::Move(float aMultiplier)
{
#pragma region TODO replace with actual input
	// wishDir: camera-relative, normalized, y = 0. stick: 0..1
	if (typeid(*myCurrentState) != typeid(MarioTurnState))
	{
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
	}

	CommonUtilities::Vector3f wishDir = myConfig.movement.GetNormalized(); //TODO replace with inputdir
	float stick = wishDir.LengthSqr() > 0;//TODO replace with inputmagnitude? built into wishdir gotten from stick?
	wishDir *= stick; 
#pragma endregion

	b3Vec3 currentVelocity = b3Body_GetLinearVelocity(HandleToId(myRB->bodyHandle));

	b3Vec3 groundVelocity = myConfig.lastMovingGroundVelocity;
	currentVelocity -= myConfig.lastMovingGroundVelocity;
	if (myConfig.grounded)
	{
		groundVelocity = b3Body_GetWorldPointVelocity(b3Shape_GetBody(myConfig.groundRayHit.shapeId), myConfig.groundRayHit.point);
		if (myConfig.wasGrounded)
			currentVelocity += myConfig.lastMovingGroundVelocity - groundVelocity;
	}

	float dx = wishDir.x * myConfig.runSpeed - currentVelocity.x;
	float dz = wishDir.z * myConfig.runSpeed - currentVelocity.z;
	float forcelength = sqrt(dx * dx + dz * dz);

	float rate = (stick > 0.f ? myConfig.accelleration : myConfig.deaccelleration) * aMultiplier;

	float maxForce = rate * Time::GetDeltaTime();
	if (forcelength > maxForce) { dx *= maxForce / forcelength; dz *= maxForce / forcelength; }

	currentVelocity.x += dx;
	currentVelocity.z += dz;
	myConfig.marioVelocity = currentVelocity;

	if (stick)
	{
		CommonUtilities::Vector3f dir = FromVec3(currentVelocity);
		dir.y = 0;
		float len = dir.LengthSqr();
		dir.Normalize();

		if (len > 100.f)
			GetEntity()->GetComponent<Geometry>()->transform.myRotation = CommonUtilities::Quaternion::FromDirection(dir);
	}

	myConfig.lastMovingGroundVelocity = groundVelocity;
	myConfig.wasGrounded = myConfig.grounded;
	b3Body_SetLinearVelocity(HandleToId(myRB->bodyHandle), currentVelocity + groundVelocity);
}

void MarioIdleState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/wait.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
}

std::unique_ptr<MarioState> MarioIdleState::OnUpdate(MarioController& aMarioController)
{
	aMarioController.Move();
	if (aMarioController.IsGrounded() == false)
		return std::make_unique<MarioFallState>();

	if (Input::IsKeyPressed(KeyCode::W) || Input::IsKeyPressed(KeyCode::A) || Input::IsKeyPressed(KeyCode::S) || Input::IsKeyPressed(KeyCode::D))
	{
		return std::make_unique<MarioRunState>();
	}

	if (Input::IsKeyPressed(KeyCode::Space))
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
	CommonUtilities::Vector3f currentVelocity = FromVec3(b3Body_GetLinearVelocity(BODYID));
	aMarioController.Move();
	CommonUtilities::Vector3f wishdir = aMarioController.myConfig.movement;

	if (aMarioController.IsGrounded() == false)
		return std::make_unique<MarioFallState>();

	if (currentVelocity.GetNormalized().Dot(wishdir) < 0 && currentVelocity.Length() > aMarioController.myConfig.runSpeed * 0.7f)
	{
		return std::make_unique<MarioTurnState>();
	}


	if (Input::GetKey(KeyCode::Space))
		return std::make_unique<MarioJumpState>();

	if (aMarioController.myConfig.movement.LengthSqr() == 0 && b3LengthSquared(aMarioController.myConfig.marioVelocity) < 10)
		return std::make_unique<MarioIdleState>();

	return nullptr;
}

void MarioJumpState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	b3Vec3 vel = b3Body_GetLinearVelocity(BODYID);
	vel.y = 0;
	b3Body_SetLinearVelocity(BODYID, vel);


	std::string animName = "Data/Meshes/mario/jump.fbx";
	myTimer = aMarioController.myConfig.additionalJumpTime;
	float jumpMult = 1;
	aMarioController.myConfig.canLounge = true;

	switch (aMarioController.myConfig.jumpIndex)
	{
	case 1:
		animName = "Data/Meshes/mario/jump2.fbx";
		jumpMult = aMarioController.myConfig.jumpmult;
		break;
	case 2:
		animName = "Data/Meshes/mario/jump3.fbx";
		jumpMult = aMarioController.myConfig.jumpmult * aMarioController.myConfig.jumpmult;
		break;
	case 10:
		animName = "Data/Meshes/mario/jumpback.fbx";
		jumpMult = aMarioController.myConfig.jumpmult * aMarioController.myConfig.jumpmult;
		break;
	case 11:
		aMarioController.myConfig.canLounge = false;
		aMarioController.myConfig.jumpIndex = 0;
		break;
	default:
		aMarioController.myConfig.jumpIndex = 0;
	}
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>(animName);
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
	
	b3Body_SetGravityScale(BODYID, aMarioController.myConfig.riseGravityScale);
	b3Body_ApplyLinearImpulseToCenter(BODYID, b3Vec3{ 0,1,0 } * aMarioController.myConfig.initialjumpForce * jumpMult * b3Body_GetMass(BODYID), true);
}

std::unique_ptr<MarioState> MarioJumpState::OnUpdate(MarioController& aMarioController)
{
	aMarioController.Move(aMarioController.myConfig.aircontrolAccMult);
	if (aMarioController.myConfig.canLounge && Input::IsKeyPressed(KeyCode::Control))
	{
		return std::make_unique<MarioLoungeState>();
	}
	
	if (Input::GetKey(KeyCode::Space) && myTimer > 0.f)
	{
		myTimer -= Time::GetDeltaTime();
		return nullptr;
	}
	
	return std::make_unique<MarioFallState>();
}


void MarioFallState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	b3Body_SetGravityScale(BODYID, aMarioController.myConfig.fallGravityScale);
}

std::unique_ptr<MarioState> MarioFallState::OnUpdate(MarioController& aMarioController)
{
	aMarioController.Move(aMarioController.myConfig.aircontrolAccMult);
	if (aMarioController.myConfig.canLounge && Input::IsKeyPressed(KeyCode::Control))
	{
		return std::make_unique<MarioLoungeState>();
	}
	if (aMarioController.myAnimator->IsLoopFinished())
	{
		std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/fall.fbx");
		aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
		aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
	}

	if (aMarioController.IsGrounded())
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
	myDuration = aMarioController.myConfig.landDuration;
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/land.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
}

std::unique_ptr<MarioState> MarioLandState::OnUpdate(MarioController& aMarioController)
{
	aMarioController.Move();
	if (myDuration > 0)
	{
		if (Input::IsKeyPressed(KeyCode::Space))
		{
			aMarioController.myConfig.jumpIndex++;
			return std::make_unique<MarioJumpState>();
		}
		myDuration -= Time::GetDeltaTime();
		return nullptr;
	}
	aMarioController.myConfig.jumpIndex = 0;
	if (aMarioController.myConfig.movement.LengthSqr() > 0)
		return std::make_unique<MarioRunState>();
		
	return std::make_unique<MarioIdleState>();
}

void MarioTurnState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/brake.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);
	myInitialVelocity = aMarioController.myConfig.marioVelocity;
}

std::unique_ptr<MarioState> MarioTurnState::OnUpdate(MarioController& aMarioController)
{
	aMarioController.myConfig.movement = FromVec3(myInitialVelocity * -1.f).GetNormalized();
	aMarioController.Move(aMarioController.myConfig.turnScale);
	if (Input::GetKey(KeyCode::Space))
	{
		aMarioController.myConfig.jumpIndex = 10;
		b3Body_SetLinearVelocity(BODYID, myInitialVelocity * -.5f);
		return std::make_unique<MarioJumpState>();
	}

	if (b3Dot(myInitialVelocity, aMarioController.myConfig.marioVelocity) <= 0)
	{
		return std::make_unique<MarioRunState>();
	}

	return nullptr;
}

void MarioLoungeState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/slide.fbx");
	aMarioController.myAnimator->SetAnimation(animationIdle, 0.2f);
	aMarioController.myAnimator->SetOverlayAnimation(nullptr, 0.2f);

	b3Body_SetGravityScale(BODYID, aMarioController.myConfig.fallGravityScale);
	b3Vec3 vel = b3Body_GetLinearVelocity(BODYID);
	vel.y = 0;
	b3Body_SetLinearVelocity(BODYID, vel);
	b3Body_ApplyLinearImpulseToCenter(BODYID, b3Normalize(aMarioController.myConfig.marioVelocity) * aMarioController.myConfig.loungeImpulse * b3Body_GetMass(BODYID), true);
}

std::unique_ptr<MarioState> MarioLoungeState::OnUpdate(MarioController& aMarioController)
{
	if (aMarioController.IsGrounded())
		return std::make_unique<MarioSlideState>();

	return nullptr;
}

void MarioLoungeState::OnExit(MarioController& aMarioController)
{
	b3Body_SetGravityScale(BODYID, 1.f);
}



void MarioSlideState::OnEnter(MarioController& aMarioController, MarioState* aFromState)
{
	b3ShapeId shape;
	b3Body_GetShapes(BODYID, &shape, 1);
	b3Shape_SetFriction(shape, aMarioController.myConfig.slideFriction);
	b3Vec3 vel = b3Body_GetLinearVelocity(BODYID);
	vel.y = 0;
	b3Body_SetLinearVelocity(BODYID, vel);
	myDuration = aMarioController.myConfig.slideStopDuration;
}

std::unique_ptr<MarioState> MarioSlideState::OnUpdate(MarioController& aMarioController)
{
	aMarioController.Move(0.f);
	if (Input::IsKeyPressed(KeyCode::Space) && aMarioController.IsGrounded())
	{
		aMarioController.myConfig.jumpIndex = 11;
		return std::make_unique<MarioJumpState>();
	}
	if (b3LengthSquared(aMarioController.myConfig.marioVelocity) < 100.f)
	{
		if (myDuration < 0)
			return std::make_unique<MarioIdleState>();
		myDuration -= Time::GetDeltaTime();
	}

	return nullptr;
	
}

void MarioSlideState::OnExit(MarioController& aMarioController)
{
	b3ShapeId shape;
	b3Body_GetShapes(BODYID, &shape, 1);
	b3Shape_SetFriction(shape, 0.f);

	b3Vec3 vel = b3Body_GetLinearVelocity(BODYID);
	float lensq = b3LengthSquared(vel);
	if (lensq > aMarioController.myConfig.slideExitBoostThreshold * aMarioController.myConfig.slideExitBoostThreshold)
	{
		const float len = sqrt(lensq);
		vel.y = 0;
		vel = b3Normalize(vel);
		b3Body_SetLinearVelocity(BODYID, vel * aMarioController.myConfig.slideExitBoostVelocity);
	}
}

void MarioConfig::Save() const
{
	std::ofstream fout;
	fout.open("marioConfig.conf", std::ios::out);

	fout << runSpeed				<< '\n';
	fout << accelleration			<< '\n';
	fout << deaccelleration			<< '\n';
	fout << turnScale				<< '\n';

	fout << initialjumpForce		<< '\n';
	fout << jumpmult				<< '\n';
	fout << additionalJumpTime		<< '\n';
	fout << riseGravityScale		<< '\n';
	fout << fallGravityScale		<< '\n';
	fout << terminalVelocity		<< '\n';
	fout << aircontrolAccMult		<< '\n';

	fout << loungeImpulse			<< '\n';
	fout << slideFriction			<< '\n';
	fout << slideStopDuration		<< '\n';
	fout << slideExitBoostThreshold << '\n';
	fout << slideExitBoostVelocity	<< '\n';
	
	fout << landDuration			<< '\n';
	fout.close();
}

void MarioConfig::Load()
{
	std::ifstream fout;
	fout.open("marioConfig.conf", std::ios::in);

	fout >> runSpeed;
	fout >> accelleration;
	fout >> deaccelleration;
	fout >> turnScale;


	fout >> initialjumpForce;
	fout >> jumpmult;
	fout >> additionalJumpTime;
	fout >> riseGravityScale;
	fout >> fallGravityScale;
	fout >> terminalVelocity;
	fout >> aircontrolAccMult;

	fout >> loungeImpulse;
	fout >> slideFriction;
	fout >> slideStopDuration;
	fout >> slideExitBoostThreshold;
	fout >> slideExitBoostVelocity;

	fout >> landDuration;
	fout.close();
}
