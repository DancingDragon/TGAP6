#pragma once
#include "IdPool.h"
#include <cassert>

class Entity;
class Scene;

struct EntityHandle
{
	friend class Entity;
	friend class EntityPool;
public:
	Entity* operator->()
	{
		assert(IsValid());
		return ptr;
	}

	Entity const* operator->() const
	{
		assert(IsValid());
		return ptr;
	}
	bool IsValid() const;
	Entity* Get();

	explicit operator bool() const
	{
		return IsValid();
	}

	bool operator <(const EntityHandle& aOther) const
	{
		return ptr < aOther.ptr;
	}

private:
	Entity* ptr = nullptr; //we could do without this but its handy...
	int index = 0;
	int version = 0;

};



class EntityPool
{

	struct Block
	{
		Block(size_t aCapacity);
		Entity* entities;
	};

public:

	struct Iterator
	{
		using iterator_category = std::forward_iterator_tag;
		using difference_type = std::ptrdiff_t;
		using value_type = Entity;
		using pointer = Entity*;
		using reference = Entity&;

		Iterator(EntityPool* aPool, int aIndex);

		int SeekNext(int aCurrent);

		Entity* operator*();
		Entity* operator++();
		bool operator==(Iterator aOther) const;
		bool operator!=(Iterator aOther) const;

		int currentIndex;
		EntityPool* pool;
	};



	EntityPool();
	~EntityPool();
	void Clear();
	void Init(Scene* aScene, size_t aInitialCapacity);
	EntityHandle CreateEntity(const char* aName = nullptr);
	void DestroyEntity(EntityHandle aHandle);
	//void DestroyEntity(Entity* aEntity);
	bool IsHandleValid(EntityHandle aHandle) const;
	Entity* GetEntity(EntityHandle aHandle);
	const Entity* GetEntity(EntityHandle aHandle) const;

	Iterator begin();
	Iterator end();

private:
	IdPool myIdPool;
	int myCapacity = 0;
	std::vector<Block> myBlocks;
	Scene* myScene = nullptr;
};
