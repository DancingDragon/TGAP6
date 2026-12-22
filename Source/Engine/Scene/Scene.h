#pragma once
#include <memory>
#include "Scene/EntityPool.h"
#include "Scene/ComponentPool.h"
#include "Navmesh/NavMesh.h"
#include <Renderer/RHI/Objects/Camera.h>
#include <mutex>
class LevelImporter;
class Texture;

struct RigidBodyDesc
{
	EntityHandle entityHandle;
	BodyDescription bodyDesc;
	ShapeDescription shapeDesc;
};

class Scene
{
public:
	Scene();
	~Scene();

	void Update();
	void BeginUpdate();
	void EndUpdate();
	void ClearEntities();
	EntityHandle CreateEntity(const char* aName = nullptr);
	void DestroyEntity(EntityHandle aHandle);
	EntityPool& GetEntities();

	template<typename T>
	ComponentPool<T>& GetComponents();

	ComponentPoolBase& GetComponentsById(int aTypeId);

	template<typename T>
	ComponentHandle<T> GetAnyComponentByType();

	void InitNavMesh(const std::string& aNavMeshFBXPath);
	const NavMesh* GetNavMesh() const;

	Camera& GetCamera();

	void Reload() { myShouldReload = true; }
	void Load(const std::string& aLevelName);
	void DoStuffLater(std::function<void()>&& aFunc) { myDeferedFuncs.push_back(std::move(aFunc)); }
	std::shared_ptr<Texture> myEnironmentMap;

	std::mutex myLoadingMutex;
private:
	bool myShouldReload = false;
	std::string myLevelToLoadName;
	EntityPool myEntityPool;
	std::vector<ComponentPoolBase*> myComponentPools;
	std::vector<EntityHandle> myAddedEntities;

	struct PrioPool
	{
		int updateOrder = 0;
		int poolId = -1;
	};
	std::vector<PrioPool> myUpdateQueue;

	std::unique_ptr<NavMesh> myNavmesh;
	Camera myCamera;
	std::vector<std::function<void()>> myDeferedFuncs;
}; 

template<typename T>
ComponentPool<T>& Scene::GetComponents()
{
	int typeId = CompTypeId::GetTypeId<T>();
	if (typeId >= myComponentPools.size())
	{
		myComponentPools.resize(typeId + 1);
	}

	if (myComponentPools[typeId] == nullptr)
	{
		bool doUpdate = ComponentTrait<T>::doUpdate;
		int updateOrder = ComponentTrait<T>::updateOrder;
		int blockSize = ComponentTrait<T>::poolBlockSize;

		if (doUpdate)
		{
			myUpdateQueue.push_back({ .updateOrder = updateOrder,.poolId = typeId });
			std::ranges::sort(myUpdateQueue, [](const PrioPool& a, const PrioPool& b) { return a.updateOrder < b.updateOrder; });
		}

		ComponentPool<T>* pool = new ComponentPool<T>(blockSize);
		myComponentPools[typeId] = pool;
	}
	return *static_cast<ComponentPool<T>*>(myComponentPools[typeId]);
}


template<typename T>
inline ComponentHandle<T> Scene::GetAnyComponentByType()
{
	auto& pool = GetComponents<T>();
	auto it = pool.begin();
	if (it != pool.end())
	{
		int index = (*it)->index - 1;
		if (pool.IsIndexValid(index))
		{
			return pool.GetComponentHandle(index);
		}
	}
	return ComponentHandle<T>();
}