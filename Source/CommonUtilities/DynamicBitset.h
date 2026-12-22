#pragma once
#include <vector>
class DynamicBitset
{

public:
	DynamicBitset();
	DynamicBitset(size_t aInitialSize);

	size_t Size() const { return myNumBits; }
	bool TestBit(size_t aIndex) const;
	void SetBit(size_t aIndex);
	void ClearBit(size_t aIndex);

	void Resize(size_t aNewSize);

	DynamicBitset& operator|=(const DynamicBitset& aOther);
	DynamicBitset& operator&=(const DynamicBitset& aOther);

private:
	std::vector<uint64_t> myData;
	size_t myNumBits = 0;
};

