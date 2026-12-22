#pragma once
#include <format>
#include <type_traits>
#include <cassert>
#include <Scene/Component.h>
#include <IdPool.h>



struct CompTypeId
{
	static int ourTypeIdCounter;
	template<typename T>
	static int GetTypeId()
	{
		static int type = ourTypeIdCounter++;
		return type;
	}
};



class ComponentPoolBase
{
public:
	struct Iterator
	{
		using iterator_category = std::forward_iterator_tag;
		using difference_type = std::ptrdiff_t;
		using value_type = Component;
		using pointer = Component*;
		using reference = Component&;

		Iterator(ComponentPoolBase* aPool, int aIndex);

		int SeekNext(int aCurrent);

		Component* operator*();
		Component* operator++();
		bool operator==(Iterator aOther) const;
		bool operator!=(Iterator aOther) const;

		int currentIndex;
		ComponentPoolBase* pool;
	};



	ComponentPoolBase();
	ComponentPoolBase(int aCapacity);
	virtual ~ComponentPoolBase();
	virtual void DestroyComponent(int aIndex) = 0;
	virtual bool IsIndexValid(int aIndex) const = 0;
	virtual void Clear() = 0;

	virtual Component* GetComponentBase(int aIndex) = 0;
	//virtual size_t GetComponentCount() const = 0;

	Iterator begin();
	Iterator end();

protected:
	std::vector<int> myVersions;
	std::vector<bool> myTaken;
};



template<typename T>
class ComponentPool;

template<typename T>
struct ComponentHandle
{
	//static_assert(std::is_base_of<Component, T>::value, "Type has to be derived from Component");

	T* operator->()
	{
		assert(IsValid());
		return Get();
	}

	T const* operator->() const
	{
		assert(IsValid());
		return Get();
	}

	bool IsValid() const
	{
		return pool && pool->IsHandleValid(*this);
	}

	T* Get()
	{
		return pool->GetComponent(index - 1);
	}

	const T* Get() const
	{
		return pool->GetComponent(index - 1);
	}

	explicit operator bool() const
	{
		return IsValid();
	}

	bool operator <(const ComponentHandle& aOther) const
	{
		return index < aOther.index;
	}

	ComponentPool<T>* pool = nullptr;
	int index = 0;
	int version = 0;
};

template<typename T>
class ComponentPool : public ComponentPoolBase
{
	static_assert(std::is_base_of<Component, T>::value, "typeid(T).name()");

	struct Block
	{
		Block(size_t aCapacity);
		T* components;
	};

	struct Iterator
	{
		using iterator_category = std::forward_iterator_tag;
		using difference_type = std::ptrdiff_t;
		using value_type = T;
		using pointer = T*;
		using reference = T&;

		Iterator(ComponentPool<T>* aPool);
		Iterator(ComponentPool<T>* aPool, int aIndex);

		int SeekNext(int aCurrent);

		T* operator*();
		T* operator++();
		bool operator==(Iterator aOther) const;
		bool operator!=(Iterator aOther) const;

		int currentIndex;
		ComponentPool<T>* pool;
	};

public:
	ComponentPool();
	ComponentPool(size_t aInitialCapacity);
	ComponentHandle<T> CreateComponent();
	void DestroyComponent(ComponentHandle<T> aHandle);
	void DestroyComponent(int aIndex) override;
	bool IsIndexValid(int aIndex) const override;
	bool IsHandleValid(ComponentHandle<T> aHandle) const;
	T* GetComponent(ComponentHandle<T> aHandle);
	const T* GetComponent(ComponentHandle<T> aHandle) const;
	int Size() const;

	void Clear() override;

	ComponentHandle<T> GetComponentHandle(int aIndex);
	ComponentHandle<T> GetComponentHandle(T* aComponent);


	T* GetComponent(int aIndex);
	const T* GetComponent(int aIndex) const;

	Component* GetComponentBase(int aIndex) override;

	Iterator begin();
	Iterator end();

private:
	IdPool myIdPool;
	int myCapacity;
	std::vector<Block> myBlocks;
};



template<typename T>
inline ComponentPool<T>::ComponentPool()
{
	assert(false);
}

template<typename T>
ComponentPool<T>::ComponentPool(size_t aInitialCapacity)
{
	myCapacity = static_cast<int>(aInitialCapacity);
	Block block(myCapacity);
	myBlocks.push_back(block);
}

template<typename T>
ComponentHandle<T> ComponentPool<T>::CreateComponent()
{
	int index = myIdPool.GetId();
	int blockIndex = index / myCapacity;
	int indexInBlock = index % myCapacity;

	if (blockIndex >= myBlocks.size())
	{
		myBlocks.push_back(Block(myCapacity));
	}


	T* comp = new (&myBlocks[blockIndex].components[indexInBlock]) T();


	comp->index = index + 1;
	comp->poolId = CompTypeId::GetTypeId<T>();

	ComponentHandle<T> handle;
	handle.pool = this;
	handle.index = index + 1;
	if (index >= myVersions.size())
	{
		myVersions.resize(static_cast<size_t>(index) + 1);
		myTaken.resize(static_cast<size_t>(index) + 1);
	}
	myTaken[index] = true;
	myVersions[index]++;
	handle.version = myVersions[index];
	return handle;
}

template<typename T>
inline void ComponentPool<T>::DestroyComponent(ComponentHandle<T> aHandle)
{
	assert(IsHandleValid(aHandle));
	DestroyComponent(aHandle.index - 1);
}

template<typename T>
inline void ComponentPool<T>::DestroyComponent(int aIndex)
{
	int index = aIndex;
	assert(myTaken.at(index));
	int blockIndex = index / myCapacity;
	int indexInBlock = index % myCapacity;

	//myBlocks[blockIndex][indexInBlock].index = 0;
	myBlocks[blockIndex].components[indexInBlock].~T();
	myTaken[index] = false;
	myIdPool.ReturnId(index);
}

template<typename T>
inline bool ComponentPool<T>::IsIndexValid(int aIndex) const
{
	int index = aIndex;
	if (index < 0 || index >= myTaken.size())
	{
		return false;
	}
	return myTaken[index];
}

template<typename T>
inline bool ComponentPool<T>::IsHandleValid(ComponentHandle<T> aHandle) const
{
	int index = aHandle.index - 1;
	//int blockIndex = index / myCapacity;
	//int indexInBlock = index % myCapacity;

	if (index < 0 || index >= myVersions.size())
	{
		return false;
	}
	if (myVersions[index] != aHandle.version)
	{
		return false;
	}
	//T* comp = &myBlocks[blockIndex].components[indexInBlock];
	//if (comp->index != aHandle.index)
	//{
	//	return false;
	//}

	return true;
}

template<typename T>
inline T* ComponentPool<T>::GetComponent(ComponentHandle<T> aHandle)
{
	assert(IsHandleValid(aHandle));
	int index = aHandle.index - 1;
	int blockIndex = index / myCapacity;
	int indexInBlock = index % myCapacity;

	return &myBlocks[blockIndex].components[indexInBlock];
}


template<typename T>
inline const T* ComponentPool<T>::GetComponent(ComponentHandle<T> aHandle) const
{
	assert(IsHandleValid(aHandle));
	int index = aHandle.index - 1;
	int blockIndex = index / myCapacity;
	int indexInBlock = index % myCapacity;

	return &myBlocks[blockIndex].components[indexInBlock];
}

template<typename T>
inline int ComponentPool<T>::Size() const
{
	return static_cast<int>(myBlocks.size()) * myCapacity;
}

template<typename T>
inline void ComponentPool<T>::Clear()
{
	for (size_t i = 0; i < myTaken.size(); i++)
	{
		if (myTaken[i]) {
			DestroyComponent(static_cast<int>(i));
		}
	}

	for (size_t blockIndex = 0; blockIndex < myBlocks.size(); blockIndex++)
	{
		free(myBlocks[blockIndex].components);
	}
	myVersions.clear();
	myTaken.clear();
	myIdPool.Reset();
}

template<typename T>
inline ComponentHandle<T> ComponentPool<T>::GetComponentHandle(int aIndex)
{
	ComponentHandle<T> handle;
	handle.pool = this;
	handle.index = aIndex + 1;
	handle.version = myVersions[aIndex];
	return handle;
}

template<typename T>
inline ComponentHandle<T> ComponentPool<T>::GetComponentHandle(T* aComponent)
{
	int index = aComponent->index - 1;
	if (IsIndexValid(index))
	{
		return GetComponentHandle(index);
	}
	return ComponentHandle<T>();
}

template<typename T>
T* ComponentPool<T>::GetComponent(int aIndex)
{
	int index = aIndex;
	int blockIndex = index / myCapacity;
	int indexInBlock = index % myCapacity;

	return &myBlocks[blockIndex].components[indexInBlock];
}

template<typename T>
inline const T* ComponentPool<T>::GetComponent(int aIndex) const
{
	int index = aIndex;
	int blockIndex = index / myCapacity;
	int indexInBlock = index % myCapacity;

	return &myBlocks[blockIndex].components[indexInBlock];
}

template<typename T>
inline Component* ComponentPool<T>::GetComponentBase(int aIndex)
{
	return GetComponent(aIndex);
}

template<typename T>
inline ComponentPool<T>::Iterator ComponentPool<T>::begin()
{
	return Iterator(this);
}

template<typename T>
inline ComponentPool<T>::Iterator ComponentPool<T>::end()
{
	return Iterator(this, -1);
}

template<typename T>
inline ComponentPool<T>::Block::Block(size_t aCapacity)
{
	components = (T*)malloc(aCapacity * sizeof(T));
}


template<typename T>
inline ComponentPool<T>::Iterator::Iterator(ComponentPool<T>* aPool, int aIndex)
{
	pool = aPool;
	currentIndex = aIndex;
}

template<typename T>
inline ComponentPool<T>::Iterator::Iterator(ComponentPool<T>* aPool)
{
	pool = aPool;
	currentIndex = SeekNext(0);
}

template<typename T>
inline int ComponentPool<T>::Iterator::SeekNext(int aCurrent)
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

template<typename T>
inline T* ComponentPool<T>::Iterator::operator*()
{
	return pool->GetComponent(currentIndex);
}

template<typename T>
inline T* ComponentPool<T>::Iterator::operator++()
{
	T* component = pool->GetComponent(currentIndex);
	currentIndex = SeekNext(currentIndex + 1);
	return component;
}

template<typename T>
inline bool ComponentPool<T>::Iterator::operator==(ComponentPool<T>::Iterator aOther) const
{
	return currentIndex == aOther.currentIndex && pool == aOther.pool;
}

template<typename T>
inline bool ComponentPool<T>::Iterator::operator!=(ComponentPool<T>::Iterator aOther) const
{
	return currentIndex != aOther.currentIndex || pool != aOther.pool;
}