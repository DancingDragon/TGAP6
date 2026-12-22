#pragma once
#include "Vector.hpp"
#include "Matrix.hpp"
#include "Quaternion.h"


class Transform
{
public:
	Transform();

	Transform(const CommonUtilities::Matrix4f& aMatrix);

	//void SetPosition(float aX, float aY, float aZ);
	//void SetRotation(CommonUtilities::Quaternion aRotation);
	//void SetScale(float aX, float aY, float aZ);

	CommonUtilities::Vector3f GetPosition() const;
	CommonUtilities::Quaternion GetRotation() const;
	//CommonUtilities::Vector3f GetScale() const;

	CommonUtilities::Matrix4f GetModelToWorld() const;

	CommonUtilities::Vector3f GetUpVector() const;	
	CommonUtilities::Vector3f GetRightVector() const;	
	CommonUtilities::Vector3f GetForwardVector() const;

	
	CommonUtilities::Vector3f TransformVector(const CommonUtilities::Vector3f& aVector) const;
	CommonUtilities::Vector3f TransformPoint(const CommonUtilities::Vector3f& aVector) const;
	CommonUtilities::Vector3f TransformDirection(const CommonUtilities::Vector3f& aVector) const;

	CommonUtilities::Vector3f InverseTransformPoint(const CommonUtilities::Vector3f& aVector) const;
	CommonUtilities::Vector3f InverseTransformDirection(const CommonUtilities::Vector3f& aVector) const;
	void Rotate(const CommonUtilities::Vector3f& aEulerAnglesInRadians);
	void Translate(const CommonUtilities::Vector3f& aTranslation);

	//doesnt scale??
	CommonUtilities::Matrix4f GetAsMatrix() const; 

	//
	Transform& FromMatrix(const CommonUtilities::Matrix4f aMatrix);

	inline Transform& operator*=(const Transform& rhs)
	{
		myPosition = TransformPoint(rhs.myPosition); //transform the point (with scale?)
		myRotation = myRotation * rhs.myRotation; //I think this is the correct order
		myScale = myScale * rhs.myScale; //order indeendent
		return *this;
	}

	inline Transform operator-(Transform rhs)
	{
		//eXcuse me wtf
		using CommonUtilities::Quaternion;
		using CommonUtilities::Vector3f;
		Transform transform;
		transform.myPosition = rhs.InverseTransformPoint(myPosition);
		transform.myRotation = (Quaternion::Inverse(rhs.myRotation) * myRotation).Normalized(); //what?
		transform.myScale = Vector3f(1 / rhs.myScale.x, 1 / rhs.myScale.y, 1 / rhs.myScale.z) * myScale;
		return transform;
	}



	CommonUtilities::Vector3f myPosition;
	CommonUtilities::Quaternion myRotation;
	CommonUtilities::Vector3f myScale;
private:

};

inline Transform operator*(Transform lhs, Transform rhs)
{
	return lhs *= rhs;
}