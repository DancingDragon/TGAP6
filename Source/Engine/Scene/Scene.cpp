#include <Engine.pch.h>
#include "Scene.h"
#include "Entity.h"
#include "GameTime.h"
#include <Renderer/RHI/Objects/Texture.h>
#include "EngineComponents/Animator.h"
#include "EngineComponents/AnimationController.h"
#include <Components/Spinning.h>
#include "EngineComponents/SpringArmCameraController.h"
#include <ResourceSystem/LevelImporter.h>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Physics/PhysicsWorld.h>
#include <Engine.h>

using namespace CommonUtilities;

int CompTypeId::ourTypeIdCounter = 0;

Scene::Scene()
{
	myEntityPool.Init(this, 128);
}

Scene::~Scene()
{
	myEntityPool.Clear();
	for (auto pool : myComponentPools)
	{
		if (pool)
		{
			pool->Clear();
		}
	}
}

void Scene::Update()
{
	if (myShouldReload)
	{
		myShouldReload = false;
		LevelImporter::ReloadLevel(*this);	
	}
	if (myLevelToLoadName != "")
	{
		ClearEntities();
		LevelImporter::LoadLevelByName(myLevelToLoadName, *this);
		myLevelToLoadName = "";
		return;
	}
	float dt = Time::GetDeltaTime();

	



	for (int i = 0; i < myComponentPools.size(); i++)
	{
		ComponentPoolBase& pool = *myComponentPools[i];
		for (Component* component : pool)
		{
			if(component->IsActive())
			{
				component->Update(dt);
			}
		}
	}


#ifdef _DEBUG
	if(myNavmesh)
		myNavmesh->DebugRender();
#endif


#ifdef _ANYDEBUG

	if(ANY_DEBUG)
	{
		//todo filter all them things
		for (int poolId = 0; poolId < myComponentPools.size(); poolId++)
		{
			ComponentPoolBase& pool = *myComponentPools[poolId];
			if (myComponentPools[poolId] == nullptr)
			{
				continue;
			}
			for (Component* component : pool)
			{
				if (component->IsActive())
				{
					component->DrawGizmos();
				}
			}
		}
	}
#endif
}
void Scene::BeginUpdate()
{
	//dont use ranged for loops because iterators can become invalidated here!
	for (int e = 0; e < myAddedEntities.size(); e++)
	{
		std::vector<Component*>& componentList = myAddedEntities[e]->GetComponents();
		for (int c = 0; c < componentList.size(); c++)
		{
			componentList[c]->InternalStart();
		}
	}
	myAddedEntities.clear();

	while (!myDeferedFuncs.empty())
	{
		auto& func = myDeferedFuncs[myDeferedFuncs.size() - 1];
		func();
		myDeferedFuncs.pop_back();
	}
	//for (SpringArmCameraController* cam : GetComponents<SpringArmCameraController>())
	//{
	//	cam->UpdateCamera(); //should only be one camera so a little silly to do a loop but oh well
	//}

	//for (PlayerBlockOutController* pboc : GetComponents<PlayerBlockOutController>())
	//{
	//	pboc->Update();
	//}

	//for (Spinning* spin : GetComponents<Spinning>())
	//{
	//	spin->Update(Time::GetDeltaTime());
	//}
}

void Scene::EndUpdate()
{

	for (Entity* ent : myEntityPool)
	{
		if (ent->_MarkedForDeath())
		{
			myEntityPool.DestroyEntity(ent->GetHandle());
		}
	}


}

void Scene::ClearEntities()
{
	myAddedEntities.clear();
	myEntityPool.Clear();
}

EntityHandle Scene::CreateEntity(const char* aName)
{
	EntityHandle handle = myEntityPool.CreateEntity(aName);
	myAddedEntities.push_back(handle);
	return handle;
}

void Scene::DestroyEntity(EntityHandle aHandle)
{
	//add to que so we dont do it mid update;
	//
	myEntityPool.DestroyEntity(aHandle);
}

EntityPool& Scene::GetEntities()
{
	return myEntityPool;
}

ComponentPoolBase& Scene::GetComponentsById(int aTypeId)
{
	return *myComponentPools.at(aTypeId);
}

void Scene::InitNavMesh(const std::string& aNavMeshFBXPath)
{
	if (myNavmesh == nullptr)
	{
		myNavmesh = std::make_unique<NavMesh>();
	}
	myNavmesh->Load(aNavMeshFBXPath);
}

const NavMesh* Scene::GetNavMesh() const
{
	return myNavmesh.get();
}

Camera& Scene::GetCamera()
{
	return myCamera;
}

void Scene::Load(const std::string& aLevelName)
{
	if (myLoadingMutex.try_lock())
	{
		myLevelToLoadName = aLevelName;
		myLoadingMutex.unlock();
	}
}
