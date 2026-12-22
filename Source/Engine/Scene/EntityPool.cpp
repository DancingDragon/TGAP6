#include <Engine.pch.h>
#include "Entity.h"
#include "EntityPool.h"
#include "Scene.h"
#include <cassert>

EntityPool::EntityPool() = default;

EntityPool::~EntityPool()
{
	Clear();
}

void EntityPool::Clear()
{

	for (size_t blockIndex = 0; blockIndex < myBlocks.size(); blockIndex++)
	{
		for (size_t entityIndex = 0; entityIndex < myCapacity; entityIndex++)
		{
			if (myBlocks[blockIndex].entities[entityIndex].myIndex > 0)
			{
				myBlocks[blockIndex].entities[entityIndex].OnDelete();
			}
		}
	}

	for (size_t blockIndex = 0; blockIndex < myBlocks.size(); blockIndex++)
	{
		delete[] myBlocks[blockIndex].entities;
	}
	myBlocks.clear();
	myIdPool.Reset();
}

void EntityPool::Init(Scene* aScene, size_t aInitialCapacity)
{
	myCapacity = static_cast<int>(aInitialCapacity);
	Block block(myCapacity);
	myBlocks.push_back(block);
	myScene = aScene;
}

EntityHandle EntityPool::CreateEntity(const char* aName)
{
	int id = myIdPool.GetId();
	int blockIndex = id / myCapacity;
	if (blockIndex >= myBlocks.size())
	{
		Block block(myCapacity);
		myBlocks.push_back(block);
	}
	int indexInBlock = id % myCapacity;
	Block block = myBlocks[blockIndex];
	Entity* entity = &block.entities[indexInBlock];

	entity->OnInit();
	entity->version++;
	entity->myIndex = id+1;
	entity->myScene = myScene;


	if (aName)
	{
		entity->myName = aName;
	}
	else
	{
		entity->myName = std::format("Entity {}:{}", entity->myIndex, entity->version);
	}


	//set the handle
	EntityHandle handle;
	handle.ptr = entity;
	handle.index = entity->myIndex;
	handle.version = entity->version;
	return handle;
}

void EntityPool::DestroyEntity(EntityHandle aHandle)
{
	if (!IsHandleValid(aHandle))
	{
		return;
	}
	Entity* entity = GetEntity(aHandle);
	entity->OnDelete();
	myIdPool.ReturnId(aHandle.index-1);
	entity->myIndex = 0; //mark as deleted
}

bool EntityPool::IsHandleValid(EntityHandle aHandle) const
{
	// null handle
	if (aHandle.ptr == nullptr || 0 == aHandle.index)
	{
		return false;
	}

	if (aHandle.ptr->myIndex != aHandle.index)
	{
		return false;
	}

	//version missmatch
	if (aHandle.ptr->version != aHandle.version)
	{
		return false;
	}

	return true;
}

Entity* EntityPool::GetEntity(EntityHandle aHandle)
{
	assert(IsHandleValid(aHandle));
	int id = aHandle.index - 1;
	int blockIndex = id / myCapacity;
	int indexInBlock = id % myCapacity;
	Block& block = myBlocks[blockIndex];
	Entity* entity = &block.entities[indexInBlock];
	return entity;
}


const Entity* EntityPool::GetEntity(EntityHandle aHandle) const
{
	assert(IsHandleValid(aHandle));
	int id = aHandle.index - 1;
	int blockIndex = id / myCapacity;
	int indexInBlock = id % myCapacity;
	//int indexInBlock = id - (myCapacity * blockIndex); //micro optimazation? or just moot
	const Block& block = myBlocks[blockIndex];
	Entity* entity = &block.entities[indexInBlock];
	return entity;
}



EntityPool::Iterator EntityPool::begin()
{
	return EntityPool::Iterator(this, 0);
}

EntityPool::Iterator EntityPool::end()
{
	return EntityPool::Iterator(this, -1);
}

EntityPool::Iterator::Iterator(EntityPool* aPool, int aIndex)
{
	pool = aPool;
	if (aIndex >= 0)
	{
		currentIndex = SeekNext(aIndex);
	}
	else
	{
		currentIndex = -1;
	}
}

int EntityPool::Iterator::SeekNext(int aCurrent)
{
	int current = aCurrent;
	//or save a vector/set of live objects? //have a next pointer?
	while (true) //if piil had a live count we could break on that as well, insted of looping all possible slots
	{

		int blockIndex = current / pool->myCapacity;
		int indexInBlock = current % pool->myCapacity;
		if (blockIndex < 0 || blockIndex >= static_cast<int>(pool->myBlocks.size()))
		{
			return -1;
		}
		const Block& block = pool->myBlocks[blockIndex];
		Entity* entity = &block.entities[indexInBlock];
		if (entity->myIndex != 0 && entity->version != 0)
		{
			return current;
		}
		current++;
	}
	return -1;
}

Entity* EntityPool::Iterator::operator*()
{
	int blockIndex = currentIndex / pool->myCapacity;
	int indexInBlock = currentIndex % pool->myCapacity;
	const Block& block = pool->myBlocks[blockIndex];
	Entity* entity = &block.entities[indexInBlock];
	return entity;
}

Entity* EntityPool::Iterator::operator++()
{
	int blockIndex = currentIndex / pool->myCapacity;
	int indexInBlock = currentIndex % pool->myCapacity;
	const Block& block = pool->myBlocks[blockIndex];
	Entity* entity = &block.entities[indexInBlock];

	currentIndex = SeekNext(currentIndex + 1);
	return entity;
}

bool EntityPool::Iterator::operator==(EntityPool::Iterator aOther) const
{
	return currentIndex == aOther.currentIndex && pool == aOther.pool;
}

bool EntityPool::Iterator::operator!=(EntityPool::Iterator aOther) const
{
	return currentIndex != aOther.currentIndex || pool != aOther.pool;
}
