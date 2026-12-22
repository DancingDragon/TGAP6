#include "CommonUtilities.pch.h"
#include "DynamicBitset.h"
#include <cassert>

constexpr size_t BITS = sizeof(uint64_t)*8;

DynamicBitset::DynamicBitset()
	:myData()
	,myNumBits(0)
{}
DynamicBitset::DynamicBitset(size_t aInitialSize)
{
	size_t numBlocks = (aInitialSize + BITS - 1) / BITS;
	myData.resize(numBlocks, 0);
	myNumBits = aInitialSize;
}

bool DynamicBitset::TestBit(size_t aIndex) const
{
	size_t blockIndex = aIndex / BITS;
	uint64_t offset = aIndex % BITS;
	uint64_t bitfield = uint64_t(1) << offset;
	return (myData[blockIndex] & bitfield) != 0;
}

void DynamicBitset::SetBit(size_t aIndex)
{
	size_t blockIndex = aIndex / BITS;
	uint64_t offset = aIndex % BITS;
	uint64_t bitfield = uint64_t(1) << offset;
	myData[blockIndex] |= bitfield;
}

void DynamicBitset::ClearBit(size_t aIndex)
{
	size_t blockIndex = aIndex / BITS;
	uint64_t offset = aIndex % BITS;
	uint64_t bitfield = uint64_t(1) << offset;
	myData[blockIndex] &= ~bitfield;
}

void DynamicBitset::Resize(size_t aNewSize)
{
	size_t numBlocks = (aNewSize + BITS - 1) / BITS;
	myData.resize(numBlocks, 0);
	myNumBits = aNewSize;
}

DynamicBitset& DynamicBitset::operator|=(const DynamicBitset& aOther)
{
	assert(aOther.myNumBits == myNumBits);
	assert(aOther.myData.size() == myData.size());
	for (size_t i = 0; i < myData.size(); i++)
	{
		myData[i] |= aOther.myData[i];
	}
	return *this;
}

DynamicBitset& DynamicBitset::operator&=(const DynamicBitset& aOther)
{
	assert(aOther.myNumBits == myNumBits);
	assert(aOther.myData.size() == myData.size());
	for (size_t i = 0; i < myData.size(); i++)
	{
		myData[i] &= aOther.myData[i];
	}
	return *this;
}
