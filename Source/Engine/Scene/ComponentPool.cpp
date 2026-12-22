#include <Engine.pch.h>
#include "ComponentPool.h"

ComponentPoolBase::ComponentPoolBase()
{
}

ComponentPoolBase::ComponentPoolBase(int aCapacity)
{
	aCapacity;
}

ComponentPoolBase::~ComponentPoolBase()
{
}

ComponentPoolBase::Iterator ComponentPoolBase::begin()
{
	return Iterator(this, 0);
}
ComponentPoolBase::Iterator ComponentPoolBase::end()
{
	return Iterator(this, -1);
}

inline ComponentPoolBase::Iterator::Iterator(ComponentPoolBase* aPool, int aIndex)
{
	pool = aPool;
	currentIndex = aIndex;
	if (aIndex >= 0)
	{
		currentIndex = SeekNext(aIndex);
	}
}

inline int ComponentPoolBase::Iterator::SeekNext(int aCurrent)
{
	if (static_cast<size_t>(aCurrent) >= pool->myTaken.size())
	{
		return -1;
	}
	int index = aCurrent;
	while (!pool->myTaken[index])
	{
		index++;
		if (index >= pool->myTaken.size())
		{
			return -1;
		}
	}
	return index;
}

Component* ComponentPoolBase::Iterator::operator*()
{
	return pool->GetComponentBase(currentIndex);
}

Component* ComponentPoolBase::Iterator::operator++()
{
	Component* component = pool->GetComponentBase(currentIndex);
	currentIndex = SeekNext(currentIndex + 1);
	return component;
}

bool ComponentPoolBase::Iterator::operator==(ComponentPoolBase::Iterator aOther) const
{
	return currentIndex == aOther.currentIndex && pool == aOther.pool;
}

bool ComponentPoolBase::Iterator::operator!=(ComponentPoolBase::Iterator aOther) const
{
	return currentIndex != aOther.currentIndex || pool != aOther.pool;
}