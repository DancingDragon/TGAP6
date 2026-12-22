#pragma once
#include <Matrix.hpp>
#include <Renderer/RHI/Objects/Texture.h>
#include <Scene/Component.h>


enum class LightType :unsigned
{
	Directional = 0,
	Point = 1,
	Spot = 2
};

struct Light : public Component
{
	Light();
	~Light();

	bool isActive = true;
	LightType type = LightType::Directional; //missmatch in types?
	CommonUtilities::Matrix4f projection; //object
	CommonUtilities::Vector3f position;
	CommonUtilities::Vector3f direction;
	CommonUtilities::Vector3f color;
	float intensity = 1.0f;
	//union these
	float range = 10.0f;
	float innerCone = 0;
	float outerCone = 0;
	//with these
	unsigned numCascades = 0;
	float cascadeRanges[3]{}; //this gives us 5 zones 0 and 1 are imlicit

	//union
	//{
	//	struct
	//	{
	//		unsigned numCascades = 0;
	//		float cascadeRanges[3]{};
	//	}directional;
	//	struct
	//	{
	//		float range = 10.0f;
	//		float innerCone = 0;
	//		float outerCone = 0;
	//	}spot;
	//	struct
	//	{
	//		float range = 10.0f;
	//	}point;
	//};

	Texture shadowMap; 

	bool Load(const nlohmann::json& someData) override;

private:
	void LoadDirLight(const nlohmann::json& someData);
	void LoadSpotLight(const nlohmann::json& someData);
	void LoadPointLight(const nlohmann::json& someData);
};