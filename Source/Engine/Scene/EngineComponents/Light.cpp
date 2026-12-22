#include <Engine.pch.h>
#include "Light.h"
#include <ThirdParty/nlohmann/nlohmann/json.hpp>
#include <ResourceSystem/LevelImporter.h>
#include <Engine/Engine.h>
#include <Renderer/Renderer.h>

Light::Light() = default;
Light::~Light() = default;


bool Light::Load(const nlohmann::json& someData)
{
    CommonUtilities::Matrix4x4<float> transform = LevelImporter::UnrealToCommonUtilitiesMatrix(someData["Transform"]);
    direction = transform.GetRow(2).ToXYZ().GetNormalized();
    position = transform.GetRow(3).ToXYZ();

    color = CommonUtilities::Vector3f(someData["Color"].get<std::vector<float>>().data());
        
    switch (someData["TypeID"].get<int>())
    {
    case 3:
        LoadPointLight(someData);
        break;
    case 4:
        LoadSpotLight(someData);
        break;
    case 5:
        LoadDirLight(someData);
        break;
    }
  

    return true;
}

void Light::LoadDirLight(const nlohmann::json& someData)
{
    type = LightType::Directional;
    numCascades = 4;
    intensity = someData["Intensity"].get<float>();

    Engine::renderer->GetRHI().CreateDepthStencil("DirLight0", { 8192,8192 }, shadowMap);
}

void Light::LoadSpotLight(const nlohmann::json& someData)
{
    type = LightType::Spot;
    innerCone = someData["InnerConeAngle"].get<float>() * Mathf::DegToRad;
    outerCone = someData["OuterConeAngle"].get<float>() * Mathf::DegToRad;
    range = someData["AttenuationRadius"].get<float>();
    intensity = someData["Intensity"].get<float>() * 100000.f;


    Engine::renderer->GetRHI().CreateDepthStencil("SpotLight", { 1024,1024 }, shadowMap);
}

void Light::LoadPointLight(const nlohmann::json& someData)
{
    type = LightType::Point;
    range = someData["AttenuationRadius"].get<float>();
    Engine::renderer->GetRHI().CreateDepthStencil("PointLight0", { 1024,1024 }, shadowMap, true);
    intensity = someData["Intensity"].get<float>() * 20000.f;

}
