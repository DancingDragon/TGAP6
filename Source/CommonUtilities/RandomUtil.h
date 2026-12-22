#pragma once
#include <random>
#include <Vector3.hpp>

namespace Random
{
	static std::random_device rd;
	static std::mt19937 gen(rd());
	static std::uniform_real_distribution<float> dist(0, 1);

	float GetRandomValue();
	float GetRandomRange(const float& aMinInclusive, const float& aMaxInclusive);

	template<typename T>
	T GetRandomIntRange(const T& aMinInclusive, const T& aMaxInclusive);

	template<class T = int>
	T GetRandomIntRange(const T& aMinInclusive, const T& aMaxInclusive)
	{
		return std::uniform_int_distribution<T> {aMinInclusive, aMaxInclusive}(rd);
	}


	template<typename T>
	std::enable_if_t<std::is_floating_point<T>::value, T> GetRange(const T& aMinInclusive, const T& aMaxInclusive) {
		return std::uniform_real_distribution<T> {aMinInclusive, aMaxInclusive}(rd);
	}

	template<typename T>
	std::enable_if_t<std::is_integral<T>::value, T> GetRange(const T& aMinInclusive, const T& aMaxExclusive) {
		return std::uniform_int_distribution<T> {aMinInclusive, aMaxExclusive-1}(rd);
	}

	CommonUtilities::Vector3f RandomOnUnitSphere();
};
