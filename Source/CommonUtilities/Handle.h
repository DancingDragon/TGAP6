#pragma once
#include <cstdint>
#include <bit>
/*
A handle with no type
Index is 32 bits integer
MagicNumber is also 32 bits, should not be set to zero if index is used and can be zero!
*/

class Handle
{
public:
	Handle() noexcept;
	Handle(uint64_t aValue) noexcept;
	Handle(int32_t aIndex, int32_t aMagicNumber) noexcept;

	int32_t GetIndex() const noexcept;
	uint32_t GetUnsignedIndex() const noexcept;

	int32_t GetMagicNumber() const noexcept;

	template<typename T>
	T* GetAsPtr() const;

	template<typename T>
	static Handle CreateFromPtr(T* aPointer);


	bool IsValid() const noexcept;

	size_t Hash() const;

	friend bool operator==(const Handle& lhs, const Handle& rhs);
	friend bool operator!=(const Handle& lhs, const Handle& rhs);

private:
	uint64_t myData = 0;
};



template<typename T>
inline T* Handle::GetAsPtr() const
{
	return std::bit_cast<T*>(myData);
}

template<typename T>
inline Handle Handle::CreateFromPtr(T* aPointer)
{
	uint64_t value = std::bit_cast<uint64_t>(aPointer);
	return Handle(value);
}


namespace std
{
	template <>
	class hash<Handle>
	{
	public:
		std::size_t operator()(const Handle& aHandle) const
		{
			return aHandle.Hash();
		}
	};
}