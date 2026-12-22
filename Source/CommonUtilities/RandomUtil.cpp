#include "CommonUtilities.pch.h"
#include "RandomUtil.h"


namespace Random
{


float GetRandomValue()
{
    return dist(rd);
}

float GetRandomRange(const float& aMinInclusive, const float& aMaxInclusive)
{
	return std::uniform_real_distribution<float>{aMinInclusive, aMaxInclusive}(rd);
}

CommonUtilities::Vector3f RandomOnUnitSphere()
{
	float theta = GetRandomRange(0, Mathf::Pi);
	float phi = GetRandomRange(0, Mathf::TwoPi);
	float x = Mathf::Sin(theta) * Mathf::Cos(phi);
	float y = Mathf::Cos(theta);
	float z = Mathf::Sin(theta) * Mathf::Sin(phi);

	return { x,y,z };
}

}