#pragma once
#pragma once
#include "Physics/PhysicsCommon.h"
#include <Scene/Component.h>

struct PhysicsMesh : public Component
{

	~PhysicsMesh();

	bool Load(const nlohmann::json& someData) override;

	bool Create(BodyHandle aBodyHandle, const PhysicsMeshDescription& aDesc);

	void DrawGizmos() override;

	BodyHandle bodyHandle;
	ShapeHandle meshShape;
	void* meshData;

};

template<>
struct ComponentTrait<PhysicsMesh>
{
	inline static const int poolBlockSize = 8;
	inline static const int updateOrder = 0;
	inline static const bool doUpdate = false;
};
