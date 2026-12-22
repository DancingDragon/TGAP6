#pragma once
#include <cstdint>
#include <Vector3.hpp>
#include <Quaternion.h>

class Entity;
struct BodyHandle;
struct ShapeHandle;

struct Filter
{
	uint64_t categoryBits = static_cast<uint64_t>(-1);
	uint64_t maskBits = static_cast<uint64_t>(-1);
};


struct SensorEvent
{
	Entity* other = nullptr;
	uint64_t categoryBit = 0;
};

struct ContactEvent
{
	Entity* other = nullptr;
	uint64_t categoryBit = 0;
};



struct ShapeDescription
{
	float density = 1.0f;
	Filter filter;
	bool enableHitEvents = false;
	bool enableContactEvents = false;
	bool enableSensorEvents = false;
	bool isSensor = false;
	void* userData = nullptr;
};


struct BodyDescription
{
	CommonUtilities::Vector3f position;
	CommonUtilities::Vector3f linearVelocity;
	CommonUtilities::Quaternion rotation;
	float angularDamping = 0.0f;
	bool isDynamic = true;
	bool isKinematic = false;
	bool isBullet = false;
	void* userData = nullptr;
	float gravityScale = 1.f;
};

struct HeightMapDescription
{
	int countX = 0;
	int countZ = 0;
	float globalMinimumHeight = 0.0f;
	float globalMaximumHeight = 0.0f;
	float* heightData = nullptr;
	bool clockwiseWinding = false;
	CommonUtilities::Vector3f scale = { 1.0f, 1.0f, 1.0f };
};

struct PhysicsMeshDescription
{
	CommonUtilities::Vector3f* vertices = nullptr;
	int vertexCount = 0;
	int* indices = nullptr;       // 3 per triangle
	int triangleCount = 0;
	bool weldVertices = true;
	bool identifyEdges = true;
};

struct HeightMapData
{
	//this is just wrapping b3HeightFiledData pointer, or alias it maybe more accuratly
};

struct RaycastHit
{
	CommonUtilities::Vector3f point;
	CommonUtilities::Vector3f normal;
	void* userData;
};




struct WorldHandle
{
	uint16_t index = 0;
	uint16_t version = 0;
};



struct BodyHandle
{
	int32_t index = 0;
	uint16_t worldId = 0;
	uint16_t version = 0;

	//ShapeHandle CreateBoxShape();
	void SetPosition(CommonUtilities::Vector3f aPosition);
	CommonUtilities::Vector3f GetPosition() const;

	void SetLinearVelocity(CommonUtilities::Vector3f aLinearVelocity);
	CommonUtilities::Vector3f GetLinearVelocity() const;

	void SetAngularVelocity(CommonUtilities::Vector3f aAngularVelocity);
	CommonUtilities::Vector3f GetAngularVelocity() const;


	void AddForce(CommonUtilities::Vector3f aForce);

	void* GetUserData() const;

	ShapeHandle CreateSphere(const ShapeDescription& aDesc, float aRadius);
	ShapeHandle CreateCapsule(const ShapeDescription& aDesc, float aRadius, float aHeight);
	ShapeHandle CreateBox(const ShapeDescription& aDesc, CommonUtilities::Vector3f aSize);
	ShapeHandle CreateHeightMap(const ShapeDescription& aShapeDesc, const HeightMapData* aHeightMapData);
	//ShapeHandle CreateTriangleMesh(const ShapeDescription& aShapeDesc, const HeightMapData* aHeightMapData);

	void Disable();

	void Enable();

	void Destroy();
};

struct ShapeHandle
{
	int32_t index = 0;
	uint16_t worldId = 0;
	uint16_t version = 0;
};

