#include <Logger.h>
#include "FreeCameraController.h"
#include "Input.h"
#include "GameTime.h"
#include <Engine/Renderer/RHI/Objects/Camera.h>

using namespace CommonUtilities;

FreeCameraController::FreeCameraController() = default;
FreeCameraController::~FreeCameraController() = default;

void FreeCameraController::Init(Camera* aCamera)
{
	myCamera = aCamera;
	myPosition = Vector3f::zero;
	myRotationY = 0;
	myRotationX = 0;
	myRotation = Quaternion::Identity;
}

void FreeCameraController::Update()
{
	Vector3f move;
	float upAxis = 0;
	if (Input::GetKey(KeyCode::Up))
	{
		move.z += 1;
	}
	if (Input::GetKey(KeyCode::Down))
	{
		move.z -= 1;
	}
	if (Input::GetKey(KeyCode::Left))
	{
		move.x -= 1;
	}
	if (Input::GetKey(KeyCode::Right))
	{
		move.x += 1;
	}
	if (Input::GetKey(KeyCode::Control))
	{
		upAxis -= 1;
	}
	if (Input::GetKey(KeyCode::Space))
	{
		upAxis += 1;
	}

	float boost = 1.0f;
	if (Input::GetKey(KeyCode::Shift))
	{
		boost = .1f;
	}

	if (Input::GetKey(KeyCode::R))
	{
		myPosition = Vector3f::zero;
		myRotationY = 0;
		myRotationX = 0;
		myRotation = Quaternion::Identity;
	}

	Vector2f mouse = Input::GetMouseDeltaRaw() * myLookSpeed;
	if (Input::GetKey(KeyCode::MouseRight))
	{
		myRotationX += mouse.y;
		myRotationX = Mathf::Clamp(myRotationX, -89.9f, 89.9f);
		myRotationY += mouse.x;
		float rotXrad = myRotationX * Mathf::DegToRad;
		float rotYrad = myRotationY * Mathf::DegToRad;
		myRotation = Quaternion::FromEulerYXZ(rotXrad, rotYrad, 0);
	}





	if (move != Vector3f::zero || upAxis != 0)
	{
		Vector3f localMove = move * myRotation;

		localMove.y += upAxis;

		localMove.Normalize();
		localMove *= myMoveSpeed * boost;
		localMove *= Time::GetDeltaTime();
		myPosition += localMove;

	}

	const Matrix4f translation = Matrix4f::CreateTranslation(myPosition);
	//const Matrix4f rotation = Matrix4f::CreateRotationAroundY(rotYrad) * Matrix4f::CreateRotationAroundY(rotXrad);
	
	Matrix4f rotation = myRotation.ToMatrix4x4();
	if (myFocus)
		rotation = CommonUtilities::Quaternion::LookAt(myPosition, myFocus->GetTransform()->GetPosition()).ToMatrix4x4();
	const Matrix4f objectToWorld = rotation * translation;

	if (myCamera)
	{
		myCamera->SetPosition(myPosition);
		myCamera->SetView(objectToWorld.GetFastInverse());
	}
}


Vector3f FreeCameraController::GetLookDirection() const
{
	return Vector3f::forward * myRotation;
}

CommonUtilities::Vector3f FreeCameraController::GetPosition() const
{
	return myPosition;
}

void FreeCameraController::SetFocus(Entity* anEntity)
{
	myFocus = anEntity;
}

Camera* FreeCameraController::GetCamera()
{
	return myCamera;
}
