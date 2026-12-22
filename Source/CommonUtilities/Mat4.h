#pragma once



class Mat4
{
public:
#pragma warning( push )
#pragma warning(disable : 4201)
	union
	{
		float values[16];
		struct
		{
			float m11, m12, m13, m14;
			float m21, m22, m23, m24;
			float m31, m32, m33, m34;
			float m41, m42, m43, m44;
		};
	};
#pragma warning( pop )


	constexpr Mat4() noexcept;
	constexpr Mat4(float aDiagonal) noexcept;
	constexpr Mat4(float aM11, float aM22 , float aM33, float aM44) noexcept;
	constexpr Mat4(float aM11, float aM12 , float aM13, float aM14, float aM21, float aM22, float aM23, float aM24, float aM31, float aM32, float aM33, float aM34, float aM41, float aM42, float aM43, float aM44) noexcept;
	
	static Mat4 CreatePerspective(float aVerticalFOVinRadians, float aAspectRatio, float aNear, float aFar) noexcept;
};

