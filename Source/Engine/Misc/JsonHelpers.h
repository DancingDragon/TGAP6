#pragma once
#include <ThirdParty/nlohmann/nlohmann/json.hpp>
#include <Vector.hpp>
#include <Curve.hpp>


namespace CommonUtilities
{
	void from_json(const nlohmann::json& aJson, Vector4f& aVector);
	void to_json(nlohmann::json& aJson, const Vector4f& aVector);

	void from_json(const nlohmann::json& aJson, Vector3f& aVector);
	void to_json(nlohmann::json& aJson, const Vector3f& aVector);

	void from_json(const nlohmann::json& aJson, Vector2f& aVector);
	void to_json(nlohmann::json& aJson, const Vector2f& aVector);

	void from_json(const nlohmann::json& aJson, Vector4i& aVector);
	void to_json(nlohmann::json& aJson, const Vector4i& aVector);



	void from_json(const nlohmann::json& aJson, Vector3i& aVector);
	void to_json(nlohmann::json& aJson, const Vector3i& aVector);
	void from_json(const nlohmann::json& aJson, Vector2i& aVector);
	void to_json(nlohmann::json& aJson, const Vector2i& aVector);
}
class Transform;
void from_json(const nlohmann::json& aJson, Transform& aTransform);
void to_json(nlohmann::json& aJson, const Transform& aTransform);


template<typename T>
void from_json(const nlohmann::json& aJson, Curve<T>& aCurve);
//void to_json(nlohmann::json& aJson, const Vector2f& aVector);


//inplementation

template<typename T>
inline void from_json(const nlohmann::json& aJson, Curve<T>& aCurve)
{
	for (const auto& colorCurveJson : aJson)
	{
		float key = colorCurveJson.value("key", 0.f);
		T value = colorCurveJson.value<T>("value", {});
		aCurve.AddKey(value, key);
	}
}
	
