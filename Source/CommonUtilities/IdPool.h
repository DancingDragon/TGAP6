#pragma once
#include <vector>
class IdPool
{
public:
	int GetId();
	void ReturnId(int aId);
	void Reset();
private:
	std::vector<int> myIds;
	int myNextId = 0;
};