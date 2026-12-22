#include <Engine.pch.h>
#include "Camera.h"
#include <cassert>

using namespace CommonUtilities;

Camera::Camera() = default;
Camera::~Camera() = default;

void Camera::Init(float aVerticalFOVInRadians, CommonUtilities::Vector2f aSize, float aNear, float aFar)
{
	mySize = aSize;
	SetPerspective(aVerticalFOVInRadians, mySize.y / mySize.x, aNear, aFar);
	myDirty = true;
}

void Camera::SetOrthographic(CommonUtilities::Vector2f aSize, float aNear, float aFar)
{
	mySize = aSize;
	myProjection = Matrix4f::CreateOrthographic(mySize.x, mySize.y, aNear, aFar);

}

void Camera::SetPerspective(float aVerticalFOVInRadians, float aAspectRatio, float aNear, float aFar)
{
	myProjection = Matrix4f::CreatePerspective(aVerticalFOVInRadians, aAspectRatio, aNear, aFar);
	myFar = aFar;
	myNear = aNear;
}

const Matrix4f& Camera::GetProjection() const
{
	return myProjection;
}

Matrix4f Camera::GetView() const
{
	if (myDirty)
	{
		return (Matrix4f::CreateTranslation(myPosition) * myRotation.ToMatrix4x4()).GetFastInverse();
	}
	return myView;
}

void Camera::SetView(const Matrix4f& aView)
{
	myDirty = false;
	myView = aView;
}


Vector3f Camera::GetNDCToWorldDir(Vector2f aScreenPosition) const
{
	//the rendering does not map to pixels! ALSO THE SIZE IS HARDCODED!!!!!!!!!!!


	//float x = aScreenPosition.x;
	//float y = aScreenPosition.y;
	//float windowWidth = 1280.f;
	//float windowHeight = 720.f;
	//float x2 = (2.0f * x) / windowWidth - 1.0f;
	//float y2 = 1.0f - (2.0f * y) / windowHeight;

	float x2 = aScreenPosition.x;
	float y2 = aScreenPosition.y;

	Vector4 dirClipSpace = Vector4f(x2, y2, 1.0, 1.0);

	Matrix4f invProj =  GetProjection().GetInverse();
	Vector4 dirEye = dirClipSpace * invProj;
	dirEye.z = 1.0;
	dirEye.w = 0.0;

	Vector4 dirWorld = dirEye * GetView().GetFastInverse();

	Vector3f dir = dirWorld.ToXYZ();
	if(!dir.IsFinite())
	{
		//LOG("")
		dir = myDirection; //
	}

	dir.Normalize();
	return dir;
}

float Camera::DistanceToDepth(float aDistance) const
{
	return -(((myNear * myFar) / aDistance) - myFar) / (myFar - myNear);
}


void Camera::SetPosition(Vector3f aPosition)
{
	if (aPosition != myPosition)
	{
		myDirty = true;
	}
	myPosition = aPosition;
}
void Camera::Translate(Vector3f aTranslation)
{
	if (aTranslation != Vector3f::zero)
	{
		myDirty = true;
	}
	myPosition += aTranslation;
}
void Camera::LookAt(Vector3f aTarget, Vector3f aUp)
{
	aTarget;
	aUp;
	//myRotation = Quaternion::LookAt(aTarget, aUp);
}
void Camera::Rotate(Vector3f aEulerInRadians)
{
	myRotation *= Quaternion::FromEulerYXZ(aEulerInRadians.x, aEulerInRadians.y, aEulerInRadians.z);
	myDirty = true;
}

void Camera::SetRotation(Vector3f aEulerInRadians) 
{
	myRotation = Quaternion::FromEulerYXZ(aEulerInRadians.x, aEulerInRadians.y, aEulerInRadians.z);
	myDirty = true;
}

