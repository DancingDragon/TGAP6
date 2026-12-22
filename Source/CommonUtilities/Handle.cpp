#include "CommonUtilities.pch.h"
#include "Handle.h"

constexpr uint64_t LO_MASK = 0xFFFFFFFF;
constexpr uint64_t HI_MASK = 0xFFFFFFFF00000000;

Handle::Handle() noexcept :myData(0)  {}

Handle::Handle(uint64_t aValue) noexcept :myData(aValue) {}

Handle::Handle(int32_t aIndex, int32_t aMagicNumber) noexcept
    :myData ( (static_cast<uint64_t>(aIndex) & LO_MASK) | ((static_cast<uint64_t>(aMagicNumber) << 32) & HI_MASK))
{}

int32_t Handle::GetIndex() const noexcept
{
    return static_cast<int32_t>(myData & LO_MASK);
}

uint32_t Handle::GetUnsignedIndex() const noexcept
{
    return static_cast<uint32_t>(myData & LO_MASK);
}

int32_t Handle::GetMagicNumber() const noexcept
{
    return static_cast<int32_t>(myData >> 32) & LO_MASK;
}

bool Handle::IsValid() const noexcept
{
    return myData != 0;
}

size_t Handle::Hash() const
{
    std::hash<uint64_t> hashFunc;
    return hashFunc(myData);
}

bool operator==(const Handle& lhs, const Handle& rhs)
{
    return lhs.myData == rhs.myData;
}

bool operator!=(const Handle& lhs, const Handle& rhs)
{
    return !(lhs == rhs);
}
