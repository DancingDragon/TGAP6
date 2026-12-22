#pragma once
#include "PhysicsCommon.h"
#include <ThirdParty/Box3D/id.h>
#include <ThirdParty/Box3D/math_functions.h>
#include <ThirdParty/Box3D/types.h>
#include <Vector3.hpp>
#include <Quaternion.h>
#include <cstdint>
#include <Vector4.hpp>


using namespace CommonUtilities;
inline Vector3f FromVec3(b3Vec3 aVec)
{
	return { aVec.x,aVec.y,aVec.z };
}

inline Vector4f FromHexCol(b3HexColor aColor)
{
	Vector4f col;
	int bits = static_cast<int>(aColor);
	col.z = static_cast<float>(bits & 0xFF) / 255.0f;
	bits >>= 8;
	col.y = static_cast<float>(bits & 0xFF) / 255.0f;
	bits >>= 8;
	col.x = static_cast<float>(bits & 0xFF) / 255.0f;
	return col;
}

inline unsigned FromBits(uint64_t b3Bits)
{
	return static_cast<unsigned>(b3Bits);
}

inline b3Vec3 ToVec3(Vector3f aVec)
{
	return { aVec.x,aVec.y,aVec.z };
}

inline Quaternion FromQuat(b3Quat aQuat)
{
	return { aQuat.v.x,aQuat.v.y,aQuat.v.z, aQuat.s };
}

inline b3Quat ToQuat(Quaternion aQuat)
{
	return { {aQuat.x,aQuat.y,aQuat.z}, aQuat.w };
}

inline b3BodyId HandleToId(BodyHandle aHandle)
{
	return b3BodyId{ .index1 = aHandle.index, .world0 = aHandle.worldId, .generation = aHandle.version };
}

inline b3ShapeId HandleToId(ShapeHandle aHandle)
{
	return b3ShapeId{ .index1 = aHandle.index, .world0 = aHandle.worldId, .generation = aHandle.version };
}

inline BodyHandle IdToHandle(b3BodyId aId)
{
	return BodyHandle{ .index = aId.index1, .worldId = aId.world0, .version = aId.generation };
}

inline ShapeHandle IdToHandle(b3ShapeId aId)
{
	return ShapeHandle{ .index = aId.index1, .worldId = aId.world0, .version = aId.generation };
}

inline b3ShapeDef ToDef(const ShapeDescription& aDesc)
{
	b3ShapeDef def = b3DefaultShapeDef();

	assert(aDesc.userData);

	def.density = aDesc.density;
	def.isSensor = aDesc.isSensor;
	def.enableSensorEvents = aDesc.enableSensorEvents;
	def.enableContactEvents = aDesc.enableContactEvents;
	def.enableHitEvents = aDesc.enableHitEvents;
	def.userData = aDesc.userData;
	def.filter.categoryBits = static_cast<uint64_t>(aDesc.filter.categoryBits);
	def.filter.maskBits = static_cast<uint64_t>(aDesc.filter.maskBits);
	def.baseMaterial.friction = 0.3f;
	return def;
}