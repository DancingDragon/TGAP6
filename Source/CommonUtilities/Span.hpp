#pragma once
#include <array>
#include <vector>
#include <cassert>

/*
	Non owning data structure for a contiguous sequence of objects.
	Basically a pointer and size pair, with some helper functions.
*/

namespace CommonUtilities
{
	
template<typename T>
class Span
{
public:
	constexpr Span() noexcept : myData(nullptr), mySize(0) {}

	constexpr Span(T* aData, size_t aSize) noexcept : myData(aData), mySize(aSize)  {}

	template<typename Type, size_t N>
	constexpr Span(std::array<Type, N>& aArray) noexcept : Span(aArray.data(), aArray.size()) {}

	template<typename Type, size_t N, typename SizeType>
	constexpr Span(std::array<Type, N>& aArray, SizeType aSize) noexcept : myData(aArray.data()), mySize(static_cast<size_t>(aSize)) {}

	template<typename Type, size_t N>
	constexpr Span(const std::array<Type, N>& aArray) noexcept : myData(aArray.data()), mySize(aArray.size()) {}

	template<typename Type, size_t N, typename SizeType>
	constexpr Span(const std::array<Type, N>& aArray, SizeType aSize) noexcept : myData(aArray.data()), mySize(static_cast<size_t>(aSize)) {}

	template<typename Type>
	constexpr Span(const std::vector<Type>& aVector) noexcept : myData(aVector.data()), mySize(aVector.size()) {}

	template<typename Type>
	constexpr Span(std::vector<Type>& aVector) noexcept : myData(aVector.data()), mySize(aVector.size()) {}

	constexpr T& operator[](size_t aIndex);
	constexpr const T& operator[](size_t aIndex) const;

	constexpr Span<T> SubSpan(size_t aOffset, size_t aCount) const;
	constexpr Span<T> SubSpan(size_t aOffset) const;

	constexpr size_t Size() const { return mySize; }
	constexpr T* Data() const { return myData; }

	constexpr T* begin() noexcept { return myData; }
	constexpr const T* begin() const noexcept { return myData; }

	constexpr T* end() noexcept { return &myData[mySize]; }
	constexpr const T* end() const noexcept { return &myData[mySize]; }

private:
	T* myData;
	size_t mySize;
};

//******************* IMPLEMENTATION *******************

template<typename T>
constexpr T& Span<T>::operator[](size_t aIndex)
{
	assert(aIndex >= 0 && aIndex < mySize);
	return myData[aIndex];
}

template<typename T>
constexpr const T& Span<T>::operator[](size_t aIndex) const
{
	assert(aIndex >= 0 && aIndex < mySize);
	return myData[aIndex];
}

template<typename T>
constexpr Span<T> Span<T>::SubSpan(size_t aOffset, size_t aCount) const
{
	assert(aOffset <= mySize && (aOffset + aCount) <= mySize);
	return Span<T>(myData + aOffset, aCount);
}

template<typename T>
constexpr Span<T> Span<T>::SubSpan(size_t aOffset) const
{
	assert(aOffset <= mySize);
	return Span<T>(myData + aOffset, mySize - aOffset);
}

}