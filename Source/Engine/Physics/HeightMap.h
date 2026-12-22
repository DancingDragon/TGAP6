#pragma once
#include "Physics/PhysicsCommon.h"
#include <Scene/Component.h>

struct HeightMap : public Component
{

	~HeightMap();

	bool Load(const nlohmann::json& someData) override;

	void DrawGizmos() override;

	void SimpleInit(int aWidth, int aHeight, float* heightData);
	BodyHandle bodyHandle;
	ShapeHandle heightMap;
	HeightMapData* heightMapData = nullptr;
};

template<>
struct ComponentTrait<HeightMap>
{
	inline static const int poolBlockSize = 8;
	inline static const int updateOrder = 0;
	inline static const bool doUpdate = false;
};

