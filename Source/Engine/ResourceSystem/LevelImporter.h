#pragma once
#include <string>
#include <Matrix.hpp>
#include <ThirdParty/nlohmann/nlohmann/json.hpp>

#include "Scene/EntityPool.h"

class Scene;

enum class ComponentType
{
	None,
	Custom = -1,
	StaticMesh = 1,
	CharacterMesh = 2,
	PointLight = 3,
	SpotLight = 4,
	DirLight = 5,
	CollisionComp = 6,
	SpringArmCamera = 9,
	Skylight = 10
};




class LevelImporter
{
public:
	static bool LoadLevel(const std::string& aJsonPath, Scene& outScene);
	static bool LoadLevelAsync(const std::string& aJsonPath, Scene& outScene);
	static bool LoadLevelByName(const std::string& aName, Scene& outScene);
	static bool ReloadLevel(Scene& outScene);
	static bool LoadCustomComponent(const nlohmann::json& aCustomComponent, const EntityHandle& aEntityHandle);

	static CommonUtilities::Matrix4x4<float> UnrealToCommonUtilitiesMatrix(CommonUtilities::Matrix4x4<float>& anUnrealMatrix);
	static CommonUtilities::Matrix4x4<float> UnrealToCommonUtilitiesMatrix(const nlohmann::json& aJsonTransform);


	static std::filesystem::path RemoveGameFromPath(const std::filesystem::path& aPath);
	static std::string lastLoadedLevel;
	static std::unordered_map<std::string, std::string> myLevels;


};
