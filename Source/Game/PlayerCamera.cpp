#include "PlayerCamera.h"
#include <Renderer/RHI/Objects/Camera.h>

PlayerCamera::PlayerCamera()
{
	CommonUtilities::Matrix4f matrisToQuaternion;

	matrisToQuaternion = CommonUtilities::Matrix4f::CreateRotationAroundY(45.f * (3.1415f / 180.f)) * matrisToQuaternion;
	matrisToQuaternion = CommonUtilities::Matrix4f::CreateRotationAroundX(57.5f * (3.1415f / 180.f)) * matrisToQuaternion;

	myTransform.myRotation = CommonUtilities::Quaternion(matrisToQuaternion);
	myDeltaVectorPosition = matrisToQuaternion.GetRow(2).ToXYZ() * -myDistanceToPlayer;
	myTransform.myPosition = myDeltaVectorPosition;
	myEntityPointer = nullptr;
}

PlayerCamera::~PlayerCamera()
{
}

void PlayerCamera::Init(Camera* aCamera)
{
	myCamera = aCamera;
}

void PlayerCamera::Update()
{
	if (myEntityPointer)
	{
		if (myTransform.myPosition - myDeltaVectorPosition != myEntityPointer->GetTransform()->myPosition)
		{
			myTransform.myPosition = myEntityPointer->GetTransform()->myPosition + myDeltaVectorPosition;
		}
	}

	if (myCamera)
	{
		myCamera->SetPosition(myTransform.myPosition);
		myCamera->SetView(myTransform.GetModelToWorld().GetFastInverse());
	}
}

void PlayerCamera::SetEntityPointer(Entity* anEntityPointer)
{
	myEntityPointer = anEntityPointer;
}

CommonUtilities::Vector3f PlayerCamera::GetPosition() const
{
	return myTransform.myPosition;
}

Camera* PlayerCamera::GetCamera()
{
	return myCamera;
}