#include "Engine.pch.h"
#include "JsonHelpers.h"
#include <Transform.h>


void CommonUtilities::from_json(const nlohmann::json& aJson, Vector4f& aVector)
{
	aVector.x = aJson[0];
	aVector.y = aJson[1];
	aVector.z = aJson[2];
	aVector.w = aJson[3];
}

void CommonUtilities::to_json(nlohmann::json& aJson, const Vector4f& aVector)
{
	aJson = { aVector.x, aVector.y, aVector.z, aVector.w };
}

void CommonUtilities::from_json(const nlohmann::json& aJson, Vector3f& aVector)
{
	aVector.x = aJson[0];
	aVector.y = aJson[1];
	aVector.z = aJson[2];
}

void CommonUtilities::to_json(nlohmann::json& aJson, const Vector3f& aVector)
{
	aJson = { aVector.x, aVector.y, aVector.z };
}

void CommonUtilities::from_json(const nlohmann::json& aJson, Vector2f& aVector)
{
	aVector.x = aJson[0];
	aVector.y = aJson[1];
}

void CommonUtilities::to_json(nlohmann::json& aJson, const Vector2f& aVector)
{
	aJson = { aVector.x, aVector.y};
}


void CommonUtilities::from_json(const nlohmann::json& aJson, Vector4i& aVector)
{
	aVector.x = aJson[0];
	aVector.y = aJson[1];
	aVector.z = aJson[2];
	aVector.w = aJson[3];
}

void CommonUtilities::to_json(nlohmann::json& aJson, const Vector4i& aVector)
{
	aJson = { aVector.x, aVector.y, aVector.z, aVector.w };
}

void from_json(const nlohmann::json& aJson, Transform& aTransform)
{
	using namespace CommonUtilities;
	aTransform.myPosition = aJson.value<Vector3f>("position", { 0,0,0 });
	Vector3f eulers = aJson.value<Vector3f>("rotation", { 0,0,0 }) * Mathf::DegToRad;
	aTransform.myRotation = Quaternion::FromEuler(eulers);
	aTransform.myScale = aJson.value<Vector3f>("scale", { 1,1,1 });
}

void to_json(nlohmann::json& aJson, const Transform& aTransform)
{
	using namespace CommonUtilities;
	aJson["position"] = aTransform.myPosition;
	aJson["rotation"] = aTransform.myRotation.ToEuler() * Mathf::RadToDeg;
	aJson["scale"] = aTransform.myScale;

}

void CommonUtilities::from_json(const nlohmann::json& aJson, Vector3i& aVector)
{
	aVector.x = aJson[0];
	aVector.y = aJson[1];
	aVector.z = aJson[2];
}

void CommonUtilities::to_json(nlohmann::json& aJson, const Vector3i& aVector)
{
	aJson = { aVector.x, aVector.y, aVector.z };
}

void CommonUtilities::from_json(const nlohmann::json& aJson, Vector2i& aVector)
{
	aVector.x = aJson[0];
	aVector.y = aJson[1];
}

void CommonUtilities::to_json(nlohmann::json& aJson, const Vector2i& aVector)
{
	aJson = { aVector.x, aVector.y };
}