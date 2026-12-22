#include "Vector.hpp"


template <typename T>
struct std::formatter<CommonUtilities::Vector2<T>> {
	constexpr auto parse(std::format_parse_context& aCtx)
	{
		return aCtx.begin();
	}
	auto format(const CommonUtilities::Vector2<T>& aVector, std::format_context& aCtx) const
	{
		return std::format_to(aCtx.out(), "({}, {})", aVector.x, aVector.y);
	}
};

template <typename T>
struct std::formatter<CommonUtilities::Vector3<T>> {
	constexpr auto parse(std::format_parse_context& aCtx)
	{
		return aCtx.begin();
	}
	auto format(const CommonUtilities::Vector3<T>& aVector, std::format_context& aCtx) const
	{
		return std::format_to(aCtx.out(), "({}, {}, {})", aVector.x, aVector.y, aVector.z);
	}
};

template <typename T>
struct std::formatter<CommonUtilities::Vector4<T>> {
	constexpr auto parse(std::format_parse_context& aCtx)
	{
		return aCtx.begin();
	}
	auto format(const CommonUtilities::Vector4<T>& aVector, std::format_context& aCtx) const
	{
		return std::format_to(aCtx.out(), "({}, {}, {}, {})", aVector.x, aVector.y, aVector.z, aVector.w);
	}
};