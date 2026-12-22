#include "CommonUtilities.pch.h"
#include "Transform.h"
#include <iostream>
#include "Matrix.hpp"

using namespace CommonUtilities;

Transform::Transform()
	: myPosition(0.f, 0.f, 0.f),
	  myRotation(Quaternion::Identity),
	myScale(1.f, 1.f, 1.f)
{

}

Transform::Transform(const CommonUtilities::Matrix4f& aMatrix)
{
	myPosition = aMatrix.GetRow(3).ToXYZ();

	myScale.x = aMatrix.GetRow(0).Length();
	myScale.y = aMatrix.GetRow(1).Length();
	myScale.z = aMatrix.GetRow(2).Length();

	Matrix4f noscale = aMatrix;
	noscale[0] = aMatrix[0] / myScale.x;
	noscale[1] = aMatrix[1] / myScale.y;
	noscale[2] = aMatrix[2] / myScale.z;
	myRotation = Quaternion(noscale);
}


Vector3f Transform::GetPosition() const
{
	return myPosition;
}

Quaternion Transform::GetRotation() const
{
	return myRotation;
}

Matrix4f Transform::GetModelToWorld() const
{
	const Matrix4f mat = Matrix4f::CreateTranslation(myPosition.x, myPosition.y, myPosition.z);
	const Matrix4f scaleMat(myScale.x, myScale.y, myScale.z, 1);
	return scaleMat * myRotation.ToMatrix4x4() * mat;

}

Vector3f Transform::GetUpVector() const
{
	return Vector3f::up * myRotation;
}

Vector3f Transform::GetRightVector() const
{
	return Vector3f::right * myRotation;
}

Vector3f Transform::GetForwardVector() const
{
	return Vector3f::forward * myRotation;
}

Vector3f Transform::TransformVector(const Vector3f& aVector) const
{
	return (aVector * myScale) * myRotation;
}


Vector3f Transform::TransformPoint(const Vector3f& aVector) const
{
	return (aVector * myScale) * myRotation + myPosition;
}

Vector3f Transform::TransformDirection(const Vector3f& aVector) const
{
	return aVector * myRotation;
}

Vector3f Transform::InverseTransformPoint(const Vector3f& aVector) const
{
	return (aVector-myPosition) * Quaternion::Inverse(myRotation) * Vector3f(1/myScale.x, 1/myScale.y, 1/myScale.z);
}

Vector3f Transform::InverseTransformDirection(const Vector3f& aVector) const
{
	return aVector * Quaternion::Inverse(myRotation);
}

void Transform::Rotate(const Vector3f& aEulerAnglesInRadians)
{
	Quaternion rotationDelta = Quaternion::FromEulerYXZ(aEulerAnglesInRadians.x, aEulerAnglesInRadians.y, aEulerAnglesInRadians.z);
	myRotation = myRotation * rotationDelta;
	//myIsDirty = true;
}

void Transform::Translate(const Vector3f& aTranslation)
{
	myPosition += aTranslation;
	//myIsDirty = true;
}

CommonUtilities::Matrix4f Transform::GetAsMatrix() const
{
	CommonUtilities::Matrix4f matrix;

	matrix[0] = GetRightVector().ToXYZ0();
	matrix[1] = GetUpVector().ToXYZ0();
	matrix[2] = GetForwardVector().ToXYZ0();
	matrix[3] = myPosition.ToXYZ1();

	return matrix;
}

Transform& Transform::FromMatrix(const CommonUtilities::Matrix4f aMatrix)
{
	float scaleX = Mathf::Sqrt(aMatrix(1,1) * aMatrix(1,1) + aMatrix(1,2) * aMatrix(1,2) + aMatrix(1,3) * aMatrix(1,3));
	float scaleY = Mathf::Sqrt(aMatrix(2,1) * aMatrix(2,1) + aMatrix(2,2) * aMatrix(2,2) + aMatrix(2,3) * aMatrix(2,3));
	float scaleZ = Mathf::Sqrt(aMatrix(3,1) * aMatrix(3,1) + aMatrix(3,2) * aMatrix(3,2) + aMatrix(3,3) * aMatrix(3,3));

	float invScaleX = 1 / scaleX;
	float invScaleY = 1 / scaleY;
	float invScaleZ = 1 / scaleZ;
	float m11 = aMatrix(1,1) * invScaleX;
	float m12 = aMatrix(1,2) * invScaleX; //?
	float m13 = aMatrix(1,3) * invScaleX;
	float m21 = aMatrix(2,1) * invScaleY;
	float m22 = aMatrix(2,2) * invScaleY; //?
	float m23 = aMatrix(2,3) * invScaleY;
	float m31 = aMatrix(3,1) * invScaleZ;
	float m32 = aMatrix(3,2) * invScaleZ; //?
	float m33 = aMatrix(3,3) * invScaleZ;

	// Output quaternion
	float w, x, y, z;

	// Determine which of w, x, y, or z has the largest absolute value
	float fourWSquaredMinus1 = m11 + m22 + m33;
	float fourXSquaredMinus1 = m11 - m22 - m33;
	float fourYSquaredMinus1 = m22 - m11 - m33;
	float fourZSquaredMinus1 = m33 - m11 - m22;

	int biggestIndex = 0;
	float fourBiggestSquaredMinus1 = fourWSquaredMinus1;
	if (fourXSquaredMinus1 > fourBiggestSquaredMinus1) {
		fourBiggestSquaredMinus1 = fourXSquaredMinus1;
		biggestIndex = 1;
	}
	if (fourYSquaredMinus1 > fourBiggestSquaredMinus1) {
		fourBiggestSquaredMinus1 = fourYSquaredMinus1;
		biggestIndex = 2;
	}
	if (fourZSquaredMinus1 > fourBiggestSquaredMinus1) {
		fourBiggestSquaredMinus1 = fourZSquaredMinus1;
		biggestIndex = 3;
	}

	// Perform square root and division
	float biggestVal = sqrt(fourBiggestSquaredMinus1 + 1.0f) * 0.5f;
	float mult = 0.25f / biggestVal;

	// Apply table to compute quaternion values
	switch (biggestIndex) {
	case 0:
		w = biggestVal;
		x = (m23 - m32) * mult;
		y = (m31 - m13) * mult;
		z = (m12 - m21) * mult;
		break;

	case 1:
		x = biggestVal;
		w = (m23 - m32) * mult;
		y = (m12 + m21) * mult;
		z = (m31 + m13) * mult;
		break;

	case 2:
		y = biggestVal;
		w = (m31 - m13) * mult;
		x = (m12 + m21) * mult;
		z = (m23 + m32) * mult;
		break;

	case 3:
		z = biggestVal;
		w = (m12 - m21) * mult;
		x = (m31 + m13) * mult;
		y = (m23 + m32) * mult;
		break;
	}


	myScale = { scaleX, scaleY, scaleZ };
	myRotation = { x,y,z,w };

	//no rotation considered
	float tx = aMatrix(4,1);
	float ty = aMatrix(4,2);
	float tz = aMatrix(4,3);

	myPosition = { tx,ty,tz };

	return *this;
}
