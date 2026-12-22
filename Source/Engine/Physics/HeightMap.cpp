#include "Engine.pch.h"
#include "HeightMap.h"
#include "Scene/Entity.h"
#include <Engine.h>
#include <Renderer/Renderer.h>
#include <Physics/PhysicsWorld.h>

using namespace CommonUtilities;

HeightMap::~HeightMap()
{
	Engine::physicsWorld->RemoveBody(bodyHandle);
	if (heightMapData)
	{
		Engine::physicsWorld->DestroyHeightMap(heightMapData);
		heightMapData = nullptr;
	}
}



bool HeightMap::Load(const nlohmann::json& someData)
{
	someData;
	return true;
}

void HeightMap::DrawGizmos()
{	
	Engine::renderer->DrawAABB(Vector3f(), Vector3f(100, 100, 100), { 0,0,1,1 });
}

void HeightMap::SimpleInit(int aWidth, int aHeight, float* heightData)
{
	BodyDescription desc;
	desc.userData = GetEntity();
	desc.isDynamic = false;
	desc.isKinematic = false;
	desc.position = GetEntity()->GetTransform()->GetPosition();
	bodyHandle = Engine::physicsWorld->CreateBody(desc);

	HeightMapDescription heightMapDesc;
	heightMapDesc.countX = aWidth;
	heightMapDesc.countZ = aHeight;
	heightMapDesc.heightData = heightData;
	heightMapDesc.globalMinimumHeight = 0.0f;
	heightMapDesc.globalMaximumHeight = 100.0f;
	heightMapDesc.scale = 100.0f;
	heightMapData = Engine::physicsWorld->CreateHeightMap(heightMapDesc);

	ShapeDescription shapeDesc;
	shapeDesc.density = 1.0f;
	shapeDesc.filter.categoryBits = static_cast<unsigned>(-1);
	shapeDesc.filter.maskBits = static_cast<unsigned>(-1);
	shapeDesc.enableHitEvents = false;
	shapeDesc.enableContactEvents = false;
	shapeDesc.enableSensorEvents = false;
	shapeDesc.isSensor = false;
	shapeDesc.userData = GetEntity();

	bodyHandle.CreateHeightMap(shapeDesc, heightMapData);
}