#pragma once
#include "Vector3.hpp"
#include "Vector4.hpp"
#include "Math.hpp"
#include <Quaternion.h>
//#include <algorithm> // For std::swap
namespace CommonUtilities {

template<typename T >
class Matrix3x3;

template<typename T >
class Matrix4x4
{
public:
	// Creates the identity matrix.
	Matrix4x4();
	Matrix4x4(const T& aValue);
	Matrix4x4(const T& m11, const T& m22, const T& m33, const T& m44);
	Matrix4x4(const T& m11, const T& m12, const T& m13, const T& m14, const T& m21, const T& m22, const T& m23, const T& m24, const T& m31, const T& m32, const T& m33, const T& m34, const T& m41, const T& m42, const T& m43, const T& m44);
	// Copies the 3x3 matrix into the top left area of the 4x4 matrix.
	Matrix4x4(const Matrix3x3<T>& aMatrix);
	// Copy Constructor.
	Matrix4x4(const Matrix4x4<T>& aMatrix) = default;
	//Assignment operator (compiler generated)
	Matrix4x4<T>& operator=(const Matrix4x4<T>& aMatrix) = default;
	// () operator for accessing element (row, column) for read/write or read, respectively.
	T& operator()(const int aRow, const int aColumn);
	const T& operator()(const int aRow, const int aColumn) const;

	Vector4<T>& operator[](int aIndex);
	const Vector4<T>& operator[](int aIndex) const;

	Matrix4x4& operator*=(const Matrix4x4& aOther);
	Matrix4x4& operator+=(const Matrix4x4& aOther);
	Matrix4x4& operator-=(const Matrix4x4& aOther);
	Matrix4x4& operator*=(const T& aScalar);


	// Creates a transposed copy of the matrix.
	Matrix4x4<T> GetTranspose() const;
	// Static functions for creating rotation matrices.
	static Matrix4x4<T> CreateRotationAroundX(const T aAngleInRadians);
	static Matrix4x4<T> CreateRotationAroundY(const T aAngleInRadians);
	static Matrix4x4<T> CreateRotationAroundZ(const T aAngleInRadians);
	static Matrix4x4<T> CreateUISpecificMatrix(const float windowSizeX, const float windowsSizeY);
	static Matrix4x4<T> CreateHeadingPitchRoll(const T aPitchInRadians, const T aHeadingInRadians, const T aRollInRadians);
	static Matrix4x4<T> CreatePitchYawRoll(const T aPitchInRadians, const T aYawInRadians, const T aRollInRadians);
	static Matrix4x4<T> CreateTranslation(const Vector3<T>& aCoord);
	static Matrix4x4<T> CreateTranslation(const T aXcoord, const T aYcoord, const T aZcoord);
	static Matrix4x4<T> CreatePerspective(const T aVerticalFOVInRadians, const T aAspectRatio, const T aNear, const T aFar);
	static Matrix4x4<T> CreateOrthographic(const T aWidth, const T aHeight, const T aNear, const T aFar);
	static Matrix4x4<T> CreateOrthographic(const T& aLeft, const T& aRight, const T& aBottom, const T& aTop, const T& aNear, const T& aFar);
	static Matrix4x4<T> CreateLookAt(const Vector3<T>& aEye, const Vector3<T>& aTarget, const Vector3<T>& aUp = Vector3<T>::up);

	static Matrix4x4<T> CreateScale(const T& aScale);
	static Matrix4x4<T> CreateScale(const T& aXscale, const T& aYscale, const T& aZscale);


	static Matrix4x4<T> CreateNDCToTextureSpace();
	
	static Matrix4x4<T> CreateNDCToTextureSpace(const Vector4<T>& aOffset);

	void Decompose(Vector3f& outPosition, Quaternion& outRotation, Vector3f& outScale) const;
	//static Matrix4x4<T> Lerp(const Vector4<T>& aStart, const Vector4<T>& aEnd, );


	// Assumes the matrix is made up of nothing but rotations and translations.
	Matrix4x4<T> GetFastInverse() const;
	Matrix4x4<T> GetInverse() const;
	T GetDeterminant() const;
	Vector4<T> GetColumn(const int aIndex) const;
	Vector4<T> GetRow(const int aIndex) const;

	static const Matrix4x4<T> Identity;

private:
#pragma warning( push )
#pragma warning(disable : 4201)
	union {
		Vector4<T> rows[4];
		T values[16];
		struct
		{
			T _m11; T _m12; T _m13; T _m14;
			T _m21; T _m22; T _m23; T _m24;
			T _m31; T _m32; T _m33; T _m34;
			T _m41; T _m42; T _m43; T _m44;
		};
	};
#pragma warning( pop )
};

template <typename T>
bool operator==(const Matrix4x4<T>& aFirst, const Matrix4x4<T>& aSecond);
template <typename T>
bool operator!=(const Matrix4x4<T>& a, const Matrix4x4<T>& aSecond);




template <typename T>
Matrix4x4<T> operator+(Matrix4x4<T> aFirst, const Matrix4x4<T>& aSecond);
template <typename T>
Matrix4x4<T> operator-(Matrix4x4<T> aFirst, const Matrix4x4<T>& aSecond);
template <typename T>
Matrix4x4<T> operator*(const Matrix4x4<T>& aFirst, const Matrix4x4<T>& aSecond);


template <typename T>
Vector4<T> operator*(const Vector4<T>& aVector, const Matrix4x4<T>& aMatrix);

//template <typename T>
//Vector3<T> operator*(const Vector3<T>& aVector, const Matrix4x4<T>& aMatrix);

template <typename T>
Matrix4x4<T> operator*(const T& aScalar, const Matrix4x4<T>& aMatrix);
template <typename T>
Matrix4x4<T> operator*(Matrix4x4<T> aMatrix, const T& aScalar);


template<typename T>
std::ostream& operator<<(std::ostream& out, const Matrix4x4<T>& m);


// ====== IMPLEMENTATIONS ======

template<typename T>
inline Matrix4x4<T>::Matrix4x4():Matrix4x4(T(1.0))
{
}

template<typename T>
inline Matrix4x4<T>::Matrix4x4(const T& aValue) : Matrix4x4(aValue, aValue, aValue, aValue)
{

}

template<typename T>
inline Matrix4x4<T>::Matrix4x4(const T& m11, const T& m22, const T& m33, const T& m44) :
	rows{ Vector4<T>(m11, 0, 0, 0), Vector4<T>(0, m22, 0, 0), Vector4<T>(0, 0, m33, 0), Vector4<T>(0, 0, 0, m44) }
{

}

template<typename T>
inline Matrix4x4<T>::Matrix4x4(const T& m11, const T& m12, const T& m13, const T& m14, const T& m21, const T& m22, const T& m23, const T& m24, const T& m31, const T& m32, const T& m33, const T& m34, const T& m41, const T& m42, const T& m43, const T& m44)
	:rows	{	Vector4<T>(m11, m12, m13, m14),
				Vector4<T>(m21, m22, m23, m24),
				Vector4<T>(m31, m32, m33, m34),
				Vector4<T>(m41, m42, m43, m44)
	}
{
}



template<typename T>
inline Matrix4x4<T>::Matrix4x4(const Matrix3x3<T>& aMatrix)
{
	rows[0] = aMatrix[0].ToXYZ0();
	rows[1] = aMatrix[1].ToXYZ0();
	rows[2] = aMatrix[2].ToXYZ0();
	rows[3] = { T(0),T(0),T(0),T(1) };
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::GetTranspose() const
{
	return Matrix4x4<T>(values[0], values[4], values[8], values[12], values[1], values[5], values[9], values[13], values[2], values[6], values[10], values[14], values[3], values[7], values[11], values[15]);
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateRotationAroundX(const T aAngleInRadians)
{
	T sin = std::sin(aAngleInRadians);
	T cos = std::cos(aAngleInRadians);
	return Matrix4x4<T>{
		T(1), T(0), T(0), T(0),
			T(0), cos, sin, T(0),
			T(0), -sin, cos, T(0),
			T(0), T(0), T(0), T(1)
	};
}
template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateRotationAroundY(const T aAngleInRadians)
{
	T sin = std::sin(aAngleInRadians);
	T cos = std::cos(aAngleInRadians);
	return Matrix4x4<T>
	{
		cos, T(0), -sin, T(0),
			T(0), T(1), T(0), T(0),
			sin, T(0), cos, T(0),
			T(0), T(0), T(0), T(1)
	};
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateRotationAroundZ(const T aAngleInRadians)
{
	T sin = std::sin(aAngleInRadians);
	T cos = std::cos(aAngleInRadians);
	return Matrix4x4<T>{
		cos, sin, T(0), T(0),
			-sin, cos, T(0), T(0),
			T(0), T(0), T(1), T(0),
			T(0), T(0), T(0), T(1)
	};
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateUISpecificMatrix(const float windowSizeX, const float windowsSizeY)
{
	//UNREFERENCED PARAMETER
	(windowsSizeY);
	float scaleX = windowSizeX / 1280.0f;
	float scaleY = windowSizeX / 720.0f;
	float scale = Math<float>::Min(scaleX, scaleY);
	//UNREFERENCED PARAMETER
	(scale);

	Matrix4x4<T> UIProj = Matrix4x4<T>();
	UIProj._m11 = 2 / 1280.f;
	UIProj._m14 = -1;
	UIProj._m22 = -2 / 720.f;
	UIProj._m24 = 1;
	UIProj._m33 = -1;
	UIProj._m44 = 1;

	return UIProj;
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateHeadingPitchRoll(const T aPitchInRadians, const T aHeadingInRadians, const T aRollInRadians)
{
	const Matrix4x4<T> pitchMatrix = CreateRotationAroundX(aPitchInRadians);
	const Matrix4x4<T> headingMatrix = CreateRotationAroundY(aHeadingInRadians);
	const Matrix4x4<T> rollMatrix = CreateRotationAroundZ(aRollInRadians);
	return headingMatrix * pitchMatrix * rollMatrix;
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreatePitchYawRoll(const T aPitchInRadians, const T aYawInRadians, const T aRollInRadians)
{
	const Matrix4x4<T> pitchMatrix = CreateRotationAroundX(aPitchInRadians);
	const Matrix4x4<T> yawMatrix = CreateRotationAroundY(aYawInRadians);
	const Matrix4x4<T> rollMatrix = CreateRotationAroundZ(aRollInRadians);
	return pitchMatrix * yawMatrix * rollMatrix;
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateTranslation(const Vector3<T>& aCoord)
{
	return CreateTranslation(aCoord.x, aCoord.y, aCoord.z);
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateTranslation(const T aXcoord, const T aYcoord, const T aZcoord)
{
	return
	{
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0,
		aXcoord, aYcoord, aZcoord, 1
	};
}


template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateScale(const T& aScale)
{
	return CreateScale(aScale, aScale, aScale);
}
template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateScale(const T& aScaleX, const T& aScaleY, const T& aScaleZ)
{
	return
	{
		aScaleX, 0, 0, 0,
		0, aScaleY, 0, 0,
		0, 0, aScaleZ, 0,
		0, 0, 0, 1
	};
}


template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreatePerspective(const T aVerticalFOVInRadians, const T aAspectRatio, const T aNear, const T aFar)
{
	const T a = T(1.0) / std::tan(aVerticalFOVInRadians / T(2.0));

	const T zoomX = a  / aAspectRatio; 
	const T zoomY = a;

	const T m33 = aFar / (aFar - aNear);
	const T m43 = -aNear * m33;

	return
	{
		zoomX, 0, 0, 0,
		0, zoomY, 0, 0,
		0, 0, m33, 1,
		0, 0, m43, 0
	};
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateOrthographic(const T aWidth, const T aHeight, const T aNear, const T aFar)
{

	const T zoomX = T(2.0) / aWidth;
	const T zoomY = T(2.0) / aHeight;
					
	const T m33 = T(1.0) / (aFar - aNear);
	const T m43 = aNear/ (aNear - aFar);

	return
	{
		zoomX, 0, 0, 0,
		0, zoomY, 0, 0,
		0, 0, m33, 0,
		0, 0, m43, 1
	};
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateOrthographic(const T& aLeft, const T& aRight, const T& aBottom, const T& aTop, const T& aNear, const T& aFar)
{

	const T m11 = T(2.0) / (aRight- aLeft);
	const T m22 = T(2.0) / (aTop - aBottom);

	const T m33 = T(1.0) / (aFar - aNear);
	const T m43 = aNear / (aNear - aFar);

	const T t0 = - (aRight + aLeft) / (aRight - aLeft);
	const T t1 = -(aTop + aBottom) / (aTop - aBottom);
	//const T t2 = T(1.0) / (aFar - aNear);

	return
	{
		m11, 0, 0, 0,
		0, m22, 0, 0,
		0, 0, m33, 0,
		t0, t1, m43, 1
	};
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateLookAt(const Vector3<T>& aEye, const Vector3<T>& aTarget, const Vector3<T>& aUp)
{
	Vector3<T> zaxis = (aTarget - aEye).GetNormalized();
	Vector3<T> xaxis = Vector3<T>::Cross(aUp, zaxis).GetNormalized();
	Vector3<T> yaxis = Vector3<T>::Cross(zaxis, xaxis);

	Matrix4x4 result;

	result._m11 = xaxis.x;
	result._m12 = yaxis.x;
	result._m13 = zaxis.x;
	result._m14 = 0.0f;
	result._m21 = xaxis.y;
	result._m22 = yaxis.y;
	result._m23 = zaxis.y;
	result._m24 = 0.0f;
	result._m31 = xaxis.z;
	result._m32 = yaxis.z;
	result._m33 = zaxis.z;
	result._m34 = 0.0f;
	result._m41 = -Vector3<T>::Dot(xaxis, aEye);
	result._m42 = -Vector3<T>::Dot(yaxis, aEye);
	result._m43 = -Vector3<T>::Dot(zaxis, aEye);
	result._m44 = 1.0f;

	return result;
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateNDCToTextureSpace()
{
	return Matrix4x4<T>(
		T(0.5), T(0),	 T(0), T(0),
		T(0),	T(-0.5), T(0), T(0),
		T(0),	T(0),	 T(1), T(0),
		T(0.5), T(0.5),  T(0), T(1)
	);
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::CreateNDCToTextureSpace(const Vector4<T>& aOffset)
{
	return CreateNDCToTextureSpace() * Matrix4x4<T>(
		aOffset.w , T(0), T(0), T(0),
		T(0), aOffset.z , T(0), T(0),
		T(0), T(0), T(1), T(0),
		aOffset.x , aOffset.y , T(0), T(1)
	);
}


template<typename T>
inline void Matrix4x4<T>::Decompose(Vector3f& outPosition, Quaternion& outRotation, Vector3f& outScale) const {}
template<>
inline void Matrix4x4<float>::Decompose(Vector3f& outPosition, Quaternion& outRotation, Vector3f& outScale) const
{
	float scaleX = Mathf::Sqrt(_m11 * _m11 + _m12 * _m12 + _m13 * _m13);
	float scaleY = Mathf::Sqrt(_m21 * _m21 + _m22 * _m22 + _m23 * _m23);
	float scaleZ = Mathf::Sqrt(_m31 * _m31 + _m32 * _m32 + _m33 * _m33);

	float invScaleX = 1 / scaleX;
	float invScaleY = 1 / scaleY;
	float invScaleZ = 1 / scaleZ;
	float m11 = _m11 * invScaleX;
	float m12 = _m12 * invScaleX; //?
	float m13 = _m13 * invScaleX;

	float m21 = _m21 * invScaleY;
	float m22 = _m22 * invScaleY; //?
	float m23 = _m23 * invScaleY;

	float m31 = _m31 * invScaleZ;
	float m32 = _m32 * invScaleZ; //?
	float m33 = _m33 * invScaleZ;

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


	outScale = { scaleX, scaleY, scaleZ };
	outRotation = { x,y,z,w };

	//no rotation considered
	float tx = _m41;
	float ty = _m42;
	float tz = _m43;

	outPosition = { tx,ty,tz };
}



template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::GetFastInverse() const
{
	Vector4<T> posInv(-rows[3].x, -rows[3].y, -rows[3].z, T(1));

	const T r11 = rows[0].x;
	const T r12 = rows[0].y;	
	const T r13 = rows[0].z;
	const T r21 = rows[1].x;
	const T r22 = rows[1].y;
	const T r23 = rows[1].z;
	const T r31 = rows[2].x;
	const T r32 = rows[2].y;
	const T r33 = rows[2].z;

	return { r11, r21, r31, T(0),
			 r12, r22, r32, T(0),
			 r13, r23, r33, T(0),
			 posInv.Dot(Vector4<T>(r11, r12, r13, T(0))),
			 posInv.Dot(Vector4<T>(r21, r22, r23, T(0))),
			 posInv.Dot(Vector4<T>(r31, r32, r33, T(0))),
			 T(1)
	};
}

template<typename T>
inline Matrix4x4<T> Matrix4x4<T>::GetInverse() const
{

	const T& m11 = rows[0][0];
	const T& m12 = rows[0][1];
	const T& m13 = rows[0][2];
	const T& m14 = rows[0][3];
	const T& m21 = rows[1][0];
	const T& m22 = rows[1][1];
	const T& m23 = rows[1][2];
	const T& m24 = rows[1][3];
	const T& m31 = rows[2][0];
	const T& m32 = rows[2][1];
	const T& m33 = rows[2][2];
	const T& m34 = rows[2][3];
	const T& m41 = rows[3][0];
	const T& m42 = rows[3][1];
	const T& m43 = rows[3][2];
	const T& m44 = rows[3][3];

	const T t11 = m23 * m34 * m42 - m24 * m33 * m42 + m24 * m32 * m43 - m22 * m34 * m43 - m23 * m32 * m44 + m22 * m33 * m44;
	const T t12 = m14 * m33 * m42 - m13 * m34 * m42 - m14 * m32 * m43 + m12 * m34 * m43 + m13 * m32 * m44 - m12 * m33 * m44;
	const T t13 = m13 * m24 * m42 - m14 * m23 * m42 + m14 * m22 * m43 - m12 * m24 * m43 - m13 * m22 * m44 + m12 * m23 * m44;
	const T t14 = m14 * m23 * m32 - m13 * m24 * m32 - m14 * m22 * m33 + m12 * m24 * m33 + m13 * m22 * m34 - m12 * m23 * m34;

	const T det = m11 * t11 + m21 * t12 + m31 * t13 + m41 * t14;
	const T idet = T(1.0) / det;

	Matrix4x4<T> ret;

	ret._m11 = t11 * idet;
	ret._m21 = (m24 * m33 * m41 - m23 * m34 * m41 - m24 * m31 * m43 + m21 * m34 * m43 + m23 * m31 * m44 - m21 * m33 * m44) * idet;
	ret._m31 = (m22 * m34 * m41 - m24 * m32 * m41 + m24 * m31 * m42 - m21 * m34 * m42 - m22 * m31 * m44 + m21 * m32 * m44) * idet;
	ret._m41 = (m23 * m32 * m41 - m22 * m33 * m41 - m23 * m31 * m42 + m21 * m33 * m42 + m22 * m31 * m43 - m21 * m32 * m43) * idet;

	ret._m12 = t12 * idet;
	ret._m22 = (m13 * m34 * m41 - m14 * m33 * m41 + m14 * m31 * m43 - m11 * m34 * m43 - m13 * m31 * m44 + m11 * m33 * m44) * idet;
	ret._m32 = (m14 * m32 * m41 - m12 * m34 * m41 - m14 * m31 * m42 + m11 * m34 * m42 + m12 * m31 * m44 - m11 * m32 * m44) * idet;
	ret._m42 = (m12 * m33 * m41 - m13 * m32 * m41 + m13 * m31 * m42 - m11 * m33 * m42 - m12 * m31 * m43 + m11 * m32 * m43) * idet;

	ret._m13 = t13 * idet;
	ret._m23 = (m14 * m23 * m41 - m13 * m24 * m41 - m14 * m21 * m43 + m11 * m24 * m43 + m13 * m21 * m44 - m11 * m23 * m44) * idet;
	ret._m33 = (m12 * m24 * m41 - m14 * m22 * m41 + m14 * m21 * m42 - m11 * m24 * m42 - m12 * m21 * m44 + m11 * m22 * m44) * idet;
	ret._m43 = (m13 * m22 * m41 - m12 * m23 * m41 - m13 * m21 * m42 + m11 * m23 * m42 + m12 * m21 * m43 - m11 * m22 * m43) * idet;

	ret._m14 = t14 * idet;
	ret._m24 = (m13 * m24 * m31 - m14 * m23 * m31 + m14 * m21 * m33 - m11 * m24 * m33 - m13 * m21 * m34 + m11 * m23 * m34) * idet;
	ret._m34 = (m14 * m22 * m31 - m12 * m24 * m31 - m14 * m21 * m32 + m11 * m24 * m32 + m12 * m21 * m34 - m11 * m22 * m34) * idet;
	ret._m44 = (m12 * m23 * m31 - m13 * m22 * m31 + m13 * m21 * m32 - m11 * m23 * m32 - m12 * m21 * m33 + m11 * m22 * m33) * idet;

	return ret;
}

template<typename T>
inline T Matrix4x4<T>::GetDeterminant() const
{
	T t11 = _m23 * _m34 * _m42 - _m24 * _m33 * _m42 + _m24 * _m32 * _m43 - _m22 * _m34 * _m43 - _m23 * _m32 * _m44 + _m22 * _m33 * _m44;
	T t12 = _m14 * _m33 * _m42 - _m13 * _m34 * _m42 - _m14 * _m32 * _m43 + _m12 * _m34 * _m43 + _m13 * _m32 * _m44 - _m12 * _m33 * _m44;
	T t13 = _m13 * _m24 * _m42 - _m14 * _m23 * _m42 + _m14 * _m22 * _m43 - _m12 * _m24 * _m43 - _m13 * _m22 * _m44 + _m12 * _m23 * _m44;
	T t14 = _m14 * _m23 * _m32 - _m13 * _m24 * _m32 - _m14 * _m22 * _m33 + _m12 * _m24 * _m33 + _m13 * _m22 * _m34 - _m12 * _m23 * _m34;

	T det = _m11 * t11 + _m21 * t12 + _m31 * t13 + _m41 * t14;
	return det;
}




template<typename T>
inline T& Matrix4x4<T>::operator()(const int aRow, const int aColumn)
{
	//1 index-.-
	return values[(aRow - 1) * 4  + (aColumn - 1)];
}

template<typename T>
inline const T& Matrix4x4<T>::operator()(const int aRow, const int aColumn) const
{
	//1 index-.-
	return values[(aRow - 1) * 4 + (aColumn - 1)];
}


template<typename T>
inline Matrix4x4<T>& Matrix4x4<T>::operator+=(const Matrix4x4<T>& aOther)
{
	rows[0] += aOther.rows[0];
	rows[1] += aOther.rows[1];
	rows[2] += aOther.rows[2];
	rows[3] += aOther.rows[3];
	return *this;
}

template<typename T>
inline Matrix4x4<T> operator+(Matrix4x4<T> aFirst, const Matrix4x4<T>& aSecond)
{
	return aFirst += aSecond;
}

template<typename T>
inline Matrix4x4<T>& Matrix4x4<T>::operator-=(const Matrix4x4<T>& aOther)
{
	rows[0] -= aOther.rows[0];
	rows[1] -= aOther.rows[1];
	rows[2] -= aOther.rows[2];
	rows[3] -= aOther.rows[3];
	return *this;
}

template<typename T>
inline Matrix4x4<T> operator-(Matrix4x4<T> aFirst, const Matrix4x4<T>& aSecond)
{
	return aFirst -= aSecond;
}

template<typename T>
inline Matrix4x4<T> operator*(const Matrix4x4<T>& aFirst, const Matrix4x4<T>& aSecond)
{
	Matrix4x4<T> result(aFirst);
	result *= aSecond;
	return result;
}

template<typename T>
inline Vector4<T> Matrix4x4<T>::GetColumn(const int aIndex) const
{
	return
	{
		rows[0][aIndex],
		rows[1][aIndex],
		rows[2][aIndex],
		rows[3][aIndex]
	};
}

template<typename T>
inline Vector4<T> Matrix4x4<T>::GetRow(const int aIndex) const
{
	return rows[aIndex];
}

template<typename T>
Vector4<T> operator*(const Vector4<T>& aVector, const Matrix4x4<T>& aMatrix)
{

	return
	{
		aVector.Dot(aMatrix.GetColumn(0)),
		aVector.Dot(aMatrix.GetColumn(1)),
		aVector.Dot(aMatrix.GetColumn(2)),
		aVector.Dot(aMatrix.GetColumn(3))
	};
}

template<typename T>
inline Matrix4x4<T>& Matrix4x4<T>::operator*=(const Matrix4x4<T>& aOther)
{
	const T a00 = rows[0][0];
	const T a01 = rows[0][1];
	const T a02 = rows[0][2];
	const T a03 = rows[0][3];

	const T a10 = rows[1][0];
	const T a11 = rows[1][1];
	const T a12 = rows[1][2];
	const T a13 = rows[1][3];

	const T a20 = rows[2][0];
	const T a21 = rows[2][1];
	const T a22 = rows[2][2];
	const T a23 = rows[2][3];

	const T a30 = rows[3][0];
	const T a31 = rows[3][1];
	const T a32 = rows[3][2];
	const T a33 = rows[3][3];

	const T b00 = aOther[0][0];
	const T b01 = aOther[0][1];
	const T b02 = aOther[0][2];
	const T b03 = aOther[0][3];

	const T b10 = aOther[1][0];
	const T b11 = aOther[1][1];
	const T b12 = aOther[1][2];
	const T b13 = aOther[1][3];

	const T b20 = aOther[2][0];
	const T b21 = aOther[2][1];
	const T b22 = aOther[2][2];
	const T b23 = aOther[2][3];

	const T b30 = aOther[3][0];
	const T b31 = aOther[3][1];
	const T b32 = aOther[3][2];
	const T b33 = aOther[3][3];

	rows[0][0] = a00 * b00 + a01 * b10 + a02 * b20 + a03 * b30;
	rows[0][1] = a00 * b01 + a01 * b11 + a02 * b21 + a03 * b31;
	rows[0][2] = a00 * b02 + a01 * b12 + a02 * b22 + a03 * b32;
	rows[0][3] = a00 * b03 + a01 * b13 + a02 * b23 + a03 * b33;
	rows[1][0] = a10 * b00 + a11 * b10 + a12 * b20 + a13 * b30;
	rows[1][1] = a10 * b01 + a11 * b11 + a12 * b21 + a13 * b31;
	rows[1][2] = a10 * b02 + a11 * b12 + a12 * b22 + a13 * b32;
	rows[1][3] = a10 * b03 + a11 * b13 + a12 * b23 + a13 * b33;
	rows[2][0] = a20 * b00 + a21 * b10 + a22 * b20 + a23 * b30;
	rows[2][1] = a20 * b01 + a21 * b11 + a22 * b21 + a23 * b31;
	rows[2][2] = a20 * b02 + a21 * b12 + a22 * b22 + a23 * b32;
	rows[2][3] = a20 * b03 + a21 * b13 + a22 * b23 + a23 * b33;
	rows[3][0] = a30 * b00 + a31 * b10 + a32 * b20 + a33 * b30;
	rows[3][1] = a30 * b01 + a31 * b11 + a32 * b21 + a33 * b31;
	rows[3][2] = a30 * b02 + a31 * b12 + a32 * b22 + a33 * b32;
	rows[3][3] = a30 * b03 + a31 * b13 + a32 * b23 + a33 * b33;
	return *this;
}


template<typename T>
inline Matrix4x4<T>& Matrix4x4<T>::operator*=(const T& aScalar)
{
	rows[0] *= aScalar;
	rows[1] *= aScalar;
	rows[2] *= aScalar;
	rows[3] *= aScalar;
	return *this;
}

template<typename T>
inline Matrix4x4<T> operator*(Matrix4x4<T> aMatrix, const T& aScalar)
{
	return aMatrix *= aScalar;
}

template<typename T>
std::ostream& operator<<(std::ostream& aOutOutStream, const Matrix4x4<T>& aMatrix)
{
	
	return aOutOutStream
		<< "[" << aMatrix(1, 1) << ", " << aMatrix(1, 2) << ", " << aMatrix(1, 3) << ", " << aMatrix(1, 4) << "]" << std::endl
		<< "[" << aMatrix(2, 1) << ", " << aMatrix(2, 2) << ", " << aMatrix(2, 3) << ", " << aMatrix(2, 4) << "]" << std::endl
		<< "[" << aMatrix(3, 1) << ", " << aMatrix(3, 2) << ", " << aMatrix(3, 3) << ", " << aMatrix(3, 4) << "]" << std::endl
		<< "[" << aMatrix(4, 1) << ", " << aMatrix(4, 2) << ", " << aMatrix(4, 3) << ", " << aMatrix(4, 4) << "]";
	
}

template<typename T>
inline Matrix4x4<T> operator*(const T& aScalar, const Matrix4x4<T>& aMatrix)
{
	return aMatrix * aScalar;
}


template<typename T>
inline Vector4<T>& Matrix4x4<T>::operator[](int aIndex)
{
	return rows[aIndex];
}
template<typename T>
inline const Vector4<T>& Matrix4x4<T>::operator[](int aIndex) const
{
	return rows[aIndex];
}

template <typename T>
inline bool operator==(const Matrix4x4<T>& aFirst, const Matrix4x4<T>& aSecond) {
	return	aFirst[0] == aSecond[0] &&
			aFirst[1] == aSecond[1] &&
			aFirst[2] == aSecond[2] &&
			aFirst[3] == aSecond[3];
}
template <typename T>
inline bool operator!=(const Matrix4x4<T>& aFirst, const Matrix4x4<T>& aSecond) {
	return !(aFirst == aSecond);
}

template<typename T>
const Matrix4x4<T> Matrix4x4<T>::Identity = Matrix4x4<T>(1);
}
