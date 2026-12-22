#include "CommonUtilities.pch.h"
#include "Mat4.h"
#include <cmath>

constexpr Mat4::Mat4() noexcept
	:Mat4(1.0f)
{
}

constexpr Mat4::Mat4(float aDiagonal) noexcept
	:Mat4(aDiagonal, aDiagonal, aDiagonal, aDiagonal)
{

}

constexpr Mat4::Mat4(float aM11, float aM22, float aM33, float aM44) noexcept
	:Mat4(aM11, 0, 0, 0, 0, aM22, 0, 0, 0, 0, aM33, 0, 0, 0, 0, aM44)
{
}

constexpr Mat4::Mat4(float aM11, float aM12, float aM13, float aM14, float aM21, float aM22, float aM23, float aM24, float aM31, float aM32, float aM33, float aM34, float aM41, float aM42, float aM43, float aM44) noexcept
	:m11(aM11),m12(aM12), m13(aM13), m14(aM14), m21(aM21), m22(aM22), m23(aM23), m24(aM24), m31(aM31), m32(aM32), m33(aM33), m34(aM34), m41(aM41), m42(aM42), m43(aM43), m44(aM44)
{
}

Mat4 Mat4::CreatePerspective(float aVerticalFOVInRadians, float aAspectRatio, float aNear, float aFar) noexcept
{
	const float a = 1.0f / std::tan(aVerticalFOVInRadians / 2.0f);

	const float zoomX = a / aAspectRatio;
	const float zoomY = a;

	const float m33 = aFar / (aFar - aNear);
	const float m43 = -aNear * m33;

	return
	{
		zoomX, 0, 0, 0,
		0, zoomY, 0, 0,
		0, 0, m33, 1,
		0, 0, m43, 0
	};
}
