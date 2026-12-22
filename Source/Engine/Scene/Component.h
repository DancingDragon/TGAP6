#pragma once
#include <ThirdParty/nlohmann/nlohmann/json.hpp>
#include <Physics/PhysicsCommon.h>


class Component;


template<typename T>
struct ComponentTrait
{
	inline static const int poolBlockSize = 128;
	inline static const int updateOrder = 0;
	inline static const bool doUpdate = true;
};

class Entity;
class Component
{
	friend class Entity;
	friend class Scene;
	friend class ComponentRegistry;
	friend class EntityPool;
public:
	Component();
	virtual ~Component();

	void InternalStart();
	virtual void Init();
	virtual void Start();
	virtual void Update(const float aDeltaTime);
	virtual void DrawGizmos();
	virtual bool Load(const nlohmann::json& someData) = 0;

	virtual void BeginSensorEvent(const SensorEvent& aEvent);
	virtual void EndSensorEvent(const SensorEvent& aEvent);
	virtual void BeginContactEvent(const ContactEvent& aEvent);

	void Destroy(); //destroy this Component (marked)
	Entity* GetEntity();
	const Entity* GetEntity() const;
	int index = 0;
	int poolId = 0;

	bool IsActive() const;
	virtual void SetActive(bool aActive);
protected:
private:

	Entity* myEntity = nullptr; // the owner
	bool myIsActive = true;
	//pointer to pool?
};


