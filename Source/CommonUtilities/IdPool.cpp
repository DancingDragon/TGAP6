#include "CommonUtilities.pch.h"
#include "IdPool.h"

void IdPool::ReturnId(int aId)
{
	myIds.push_back(aId);
}

void IdPool::Reset()
{
	myNextId = 0;
	myIds.clear();
}


int IdPool::GetId()
{
	if (myIds.empty())
	{
		return myNextId++;
	}
	int id = myIds.back();
	myIds.pop_back();
	return id;
}