#pragma once
#include <cmath>
#include <type_traits>
#include <algorithm>


#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif


template<typename T>
class Math;
template<typename T>
static constexpr std::enable_if_t<std::is_floating_point<T>::value, bool> _Approx(T a, T b)
{
	return (a < b + Math<T>::Epsilon) && (a > b - Math<T>::Epsilon);
}

template<typename T>
static constexpr std::enable_if_t<!std::is_floating_point<T>::value, bool> _Approx(T a, T b)
{
	return a == b;
}

template<typename T>
class Math
{
public:




	//constexpr static float Epsilon = static_cast<T>(0.00001);
	static const T Epsilon;

	constexpr static T Pi = static_cast<T>(3.14159265359);
	constexpr static T TwoPi = Pi * static_cast<T>(2.0);
	constexpr static T HalfPi = Pi / static_cast<T>(2.0);
	constexpr static T DegToRad = Pi / static_cast<T>(180.0);
	constexpr static T RadToDeg = static_cast<T>(180.0) / Pi;


	static T Sqrt(T aValue)
	{
		return std::sqrt(aValue);
	}

	static T Sin(T aAngleInRadians)
	{
		return std::sin(aAngleInRadians);
	}

	static T Cos(T aAngleInRadians)
	{
		return std::cos(aAngleInRadians);
	}

	static T Tan(T aAngleInRadians)
	{
		return std::tan(aAngleInRadians);
	}

	static T Atan2(T aY, T aX)
	{
		return std::atan2(aY, aX);
	}

	/// <summary>
/// Safe way to compare floats, will not allow NaNs to slip through!
/// </summary>
/// <param name="value">number to check</param>
/// <param name="min">(inclusive)</param>
/// <param name="max">(inclusive)</param>
/// <returns>true if value is in range [min...max]</returns>
	static constexpr bool NumberInRange(T value, T min, T max)
	{
		if (value >= min && value <= max)
		{
			return true;
		}
		return false;
	}

	static T Max(T a, T b)
	{
		return std::max(a, b);
	}

	static T Min(T a, T b)
	{
		return std::min(a, b);
	}

	static T Clamp(T value, T min, T max)
	{
		return std::min(max, std::max(min, value));
	}

	static T Clamp01(T value)
	{
		return Clamp(value, T(0.0), T(1.0));
	}

	template<typename TValue>
	static TValue Lerp(TValue from, TValue to, T t)
	{
		return from + (to - from) * Clamp01(t);
	}

	template<typename TValue>
	static T InverseLerp(TValue from, TValue to, T t)
	{
		return Clamp01((t - from) / (to - from));
	}

	template<typename TValue>
	static T LerpUnclamped(TValue from, TValue to, T t)
	{
		return from + (to - from) * t;
	}

	template<typename TValue>
	static T InverseLerpUnclamped(TValue from, TValue to, T t)
	{
		return (t - from) / (to - from);
	}

	template<typename TValue>
	static TValue Remap(TValue originalFrom, TValue originalTo, TValue targetFrom, TValue targetTo, T t)
	{
		TValue rel = InverseLerp(originalFrom, originalTo, t);
		return Lerp(targetFrom, targetTo, rel);
	}

	static bool Approximately(T a, T b, T epsilon = Epsilon)
	{
		return NumberInRange(a, b - epsilon, b + epsilon);
	}

	static bool IsZero(T a, T epsilon = Epsilon)
	{
		return (a <= epsilon) && (a >= -epsilon);
	}
	static bool Approx(T a, T b)
	{
		return _Approx(a, b);
	}

	static constexpr T _Abs(const T aValue)
	{
		return (aValue < 0) ? -aValue : aValue;
	}
	static T Abs(T aValue)
	{
		return std::abs(aValue);
	}

};

using Mathf = Math<float>;
using Mathd = Math<double>;

constexpr float Math<float>::Epsilon = 0.00001f;
constexpr double Math<double>::Epsilon = 0.000001;

template<typename T>
const T Math<T>::Epsilon = static_cast<T>(0.00001);


