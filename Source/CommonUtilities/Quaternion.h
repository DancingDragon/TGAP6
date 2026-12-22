#pragma once
#include "Vector.hpp"

namespace CommonUtilities
{
	template<typename T>
	class Matrix4x4;

struct Quaternion
{
public: //TODO: everything public?
	float x;
	float y;
	float z;
	float w;
	Quaternion();
	Quaternion(float aX, float aY, float aZ, float aW);

	Quaternion(const Matrix4x4<float>& aMatrix);

	Quaternion(const Quaternion&) = default;
	~Quaternion() = default;
	//Quaternion(const Vec4& v)

	float SqMagnitude() const;

	float Magnitude() const;

	Quaternion Normalized() const;

	static Quaternion AngleAxis(float aAngleInRadians, const Vector3f& aAxis);

	//static Quaternion FromEulerZYX(float aX, float aY, float aZ);
	static Quaternion FromEulerYXZ(float aX, float aY, float aZ);
	static Quaternion FromEulerXYZ(float aX, float aY, float aZ);

	static Quaternion FromEuler(Vector3f aEulerInRadians);
	Vector3f ToEuler() const;

	static Quaternion LookAt(const Vector3f& aPostition, const Vector3f& aTarget, const Vector3f aUp = Vector3f::up);
	static Quaternion FromDirection(const Vector3f& aDirection, const Vector3f aUp = Vector3f::up);

	static Quaternion Pow(const Quaternion& q, const float aExponent);

	static Quaternion Conjugate(const Quaternion& aQuaternion);

	static Quaternion Inverse(const Quaternion& aQuaternion);

	static float Dot(const Quaternion& aQuaternionA, const Quaternion& aQuaternionB);

	static Quaternion Slerp(const Quaternion& aFrom, const Quaternion& aTo, float aT);

	Matrix4x4<float> ToMatrix4x4() const;

	Quaternion operator*(const Quaternion& aOther) const;

	Quaternion& operator*=(const Quaternion& aOther);

	static const Quaternion Identity;
};


Vector3f operator*(const Vector3f& aVector, const Quaternion& aQuaternion);

std::ostream& operator<<(std::ostream& aOutStream, const Quaternion& aQuaternion);
}