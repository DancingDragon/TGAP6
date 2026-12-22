#include <Engine.pch.h>

#include "PhysicsCommon.h"
#include <ThirdParty/Box3D/box3d.h>
#include "Box3DTranslations.h"
#include <ThirdParty/Box3D/types.h>
#include <Vector3.hpp>
#include <ThirdParty/Box3D/collision.h>


using namespace CommonUtilities;


void BodyHandle::SetPosition(Vector3f aPosition)
{
	const auto id = HandleToId(*this);
	b3Body_SetTransform(id, ToVec3(aPosition), b3Body_GetRotation(id));
}

Vector3f BodyHandle::GetPosition() const
{
	return FromVec3(b3Body_GetPosition(HandleToId(*this)));
}

void BodyHandle::SetLinearVelocity(Vector3f aVelocity)
{
	const auto id = HandleToId(*this);
	b3Body_SetLinearVelocity(id, ToVec3(aVelocity));
}

Vector3f BodyHandle::GetLinearVelocity() const
{
	const auto id = HandleToId(*this);
	return FromVec3(b3Body_GetLinearVelocity(id));
}

void BodyHandle::SetAngularVelocity(Vector3f aVelocity)
{
	const auto id = HandleToId(*this);
	b3Body_SetAngularVelocity(id, ToVec3(aVelocity));
}

Vector3f BodyHandle::GetAngularVelocity() const
{
	const auto id = HandleToId(*this);
	return FromVec3(b3Body_GetAngularVelocity(id));
}


void BodyHandle::AddForce(Vector3f aForce)
{
	const auto id = HandleToId(*this);
	b3Body_ApplyForceToCenter(id, ToVec3(aForce), false);
}

void* BodyHandle::GetUserData() const
{
	const auto id = HandleToId(*this);
	return b3Body_GetUserData(id);
}

ShapeHandle BodyHandle::CreateSphere(const ShapeDescription& aDesc, float aRadius)
{
	const auto id = HandleToId(*this);
	b3ShapeDef def = ToDef(aDesc);
	b3Sphere sphere
	{
		.radius = aRadius
	};
	return IdToHandle(b3CreateSphereShape(id, &def, &sphere));
}

ShapeHandle BodyHandle::CreateCapsule(const ShapeDescription& aDesc, float aRadius, float aHeight)
{
	const auto id = HandleToId(*this);

	b3ShapeDef def = ToDef(aDesc);

	b3Capsule capsule
	{
		.center1 = {0,0,0},
		.center2 = {0,aHeight,0},
		.radius = aRadius
	};
	return IdToHandle(b3CreateCapsuleShape(id, &def, &capsule));
}

ShapeHandle BodyHandle::CreateBox(const ShapeDescription& aDesc, Vector3f aSize)
{

	const auto id = HandleToId(*this);
	b3ShapeDef def = ToDef(aDesc);
	b3BoxHull box = b3MakeBoxHull(aSize.x * .5f, aSize.y * .5f, aSize.z * .5f);
	
	return IdToHandle(b3CreateHullShape(HandleToId(*this), &def, &box.base));
}

ShapeHandle BodyHandle::CreateHeightMap(const ShapeDescription& aShapeDesc, const HeightMapData* aHeightData)
{
	const auto id = HandleToId(*this);
	b3ShapeDef shapeDef = ToDef(aShapeDesc);

	b3HeightFieldData* hf = reinterpret_cast<b3HeightFieldData*>(const_cast<HeightMapData*>(aHeightData)); //flippin hell
	return IdToHandle(b3CreateHeightFieldShape(id, &shapeDef, hf));
}

void BodyHandle::Disable()
{
	const auto id = HandleToId(*this);
	b3Body_Disable(id);
}


void BodyHandle::Enable()
{
	const auto id = HandleToId(*this);
	b3Body_Enable(id);
}

void BodyHandle::Destroy()
{
	b3DestroyBody(HandleToId(*this));
}
