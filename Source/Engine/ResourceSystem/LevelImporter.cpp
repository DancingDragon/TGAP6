#include <Engine.pch.h>
#include "LevelImporter.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <Config/Config.h>
#include <Renderer/RHI/Objects/Mesh.h>
#include <Scene/EngineComponents/AnimationController.h>
#include <Scene/EngineComponents/Animator.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Scene/EngineComponents/Light.h>
#include <Scene/EngineComponents/SpringArmCameraController.h>
#include <ThirdParty/nlohmann/nlohmann/json.hpp>

#include <ThreadPool.h>
#include "AssetLibrary.h"
#include "Scene/CustomComponentRegistry.h"
#include "Scene/Entity.h"
#include <Scene/EngineComponents/Rigidbody.h>
#include <Physics/PhysicsCommon.h>
#include <Physics/PhysicsWorld.h>
#include <Components/Trigger.h>





#include <Physics/PhysicsMesh.h>
using namespace CommonUtilities;

std::string LevelImporter::lastLoadedLevel = "";
std::unordered_map<std::string, std::string> LevelImporter::myLevels;


bool LoadLandscape(const nlohmann::json& actor, EntityHandle& inoutEntityhandle, const std::filesystem::path& aDataPath)
{
	std::string name = actor["Name"];
	//Get x, y from name
	std::regex nameRegex(".*?_(\\d)_(\\d)");
	std::smatch match;

	std::string landscapeFilename;
	std::string splatmapFilename;
	std::string heightmapFilename;
	if (std::regex_search(name, match, nameRegex))
	{
		landscapeFilename = "Landscape_x" + match[1].str() + "_y" + match[2].str();
		heightmapFilename = "HeightmapTest_x" + match[1].str() + "_y" + match[2].str();
		//heightmapFilename += ".png";
		splatmapFilename = landscapeFilename;
		landscapeFilename += ".fbx";
	}
	else
		return false;


	LOG("Found first hm {}", heightmapFilename);

	std::regex splatmapRegex(std::format(R"(T_(.*){}\((\d+),(\d+)\)_FX.dds)", splatmapFilename));

	std::string splatName;
	CommonUtilities::Vector2<unsigned> splatSize;
	for (const auto& entry : std::filesystem::directory_iterator(aDataPath.parent_path()))
	{
		if (entry.path().extension() == ".dds")
		{
			std::string s = entry.path().filename().string();
			if (std::regex_search(s, match, splatmapRegex))
			{
				splatmapFilename = entry.path().string();
				splatSize = { static_cast<unsigned>(std::stoi(match[2].str())), static_cast<unsigned>(std::stoi(match[3].str())) };
				break;
			}
		}
		if (entry.path().extension() == ".png")
		{
			if (entry.path().stem().generic_string().compare(heightmapFilename) == 0)
			{
				heightmapFilename = entry.path().generic_string();
			}
		}

	}

	std::filesystem::path landscapefilePath = aDataPath;
	landscapefilePath.replace_filename(landscapeFilename);
	if (std::filesystem::exists(landscapefilePath))
	{
		ComponentHandle<Geometry> geom = inoutEntityhandle->AddComponent<Geometry>();
		CommonUtilities::Matrix4f mat{ 1, 0, 0, 0,
										0, 1, 0, 0,
										0, 0, 1, 0,
										0, 0, 0, 1 };
		*inoutEntityhandle->GetTransform() = mat;

		

		geom->Load(landscapefilePath.string(), mat);
		geom->transform.Rotate({ 0, 90.f * Mathf::DegToRad, 0 });

		{




		auto heightMap = inoutEntityhandle->AddComponent<PhysicsMesh>();
		
		Transform transform = geom->transform;

		BodyDescription desc;
		desc.userData = inoutEntityhandle.Get();
		desc.isDynamic = false;
		desc.isKinematic = false;
		desc.position = transform.GetPosition();
		desc.rotation = transform.GetRotation();
		




		PhysicsMesh* physMesh = heightMap.Get();

		inoutEntityhandle->GetScene()->DoStuffLater([=]() {

			std::vector<Vector3f> verts;
			for (const auto& vert : geom->mesh->GetVertices())
			{
				verts.push_back(vert.position.ToXYZ());
			}

			PhysicsMeshDescription physMeshDesc;
			physMeshDesc.indices = (int*)geom->mesh->GetIndices().data();
			physMeshDesc.triangleCount = (int)geom->mesh->GetIndices().size() / 3;
			physMeshDesc.weldVertices = true;
			physMeshDesc.identifyEdges = true;
			physMeshDesc.vertices = verts.data();
			physMeshDesc.vertexCount = (int)verts.size();

			physMesh->bodyHandle = Engine::physicsWorld->CreateBody(desc);
			physMesh->Create(heightMap->bodyHandle, physMeshDesc);
			});

		}

		std::shared_ptr<MaterialInstance> material = MaterialInstance::Create("name", Engine::assetLibrary->GetAsset<Material>("M_Landscape"));
		{
			std::shared_ptr<Texture> albedoT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundDirt_C.dds");
			std::shared_ptr<Texture> normalT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundDirt_N.dds");
			std::shared_ptr<Texture> materialT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundDirt_M.dds");
			
			material->SetTexture(0, albedoT);
			material->SetTexture(1, normalT);
			material->SetTexture(2, materialT);
		}
		{
			std::shared_ptr<Texture> albedoT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundGrass_C.dds");
			std::shared_ptr<Texture> normalT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundGrass_N.dds");
			std::shared_ptr<Texture> materialT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundGrass_M.dds");
			material->SetTexture(3, albedoT);
			material->SetTexture(4, normalT);
			material->SetTexture(5, materialT);
		}
		{
			std::shared_ptr<Texture> albedoT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundSand_C.dds");
			std::shared_ptr<Texture> normalT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundSand_N.dds");
			std::shared_ptr<Texture> materialT = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/Texture/T_GroundSand_M.dds");
			material->SetTexture(6, albedoT);
			material->SetTexture(7, normalT);
			material->SetTexture(8, materialT);
		}

		material->SetValue("MB_width", static_cast<float>(splatSize.x));
		material->SetValue("MB_height", static_cast<float>(splatSize.y));


		std::shared_ptr<Texture> splatmap = Engine::assetLibrary->GetAsset<Texture>(splatmapFilename);
		material->SetTexture(9, splatmap);

		geom->AddMaterial(0, material);
		return true;
	}
	return false;
}

bool LevelImporter::ReloadLevel(Scene& outScene)
{
	outScene.ClearEntities();
	return LevelImporter::LoadLevel(LevelImporter::lastLoadedLevel, outScene);
}

bool LevelImporter::LoadLevelAsync(const std::string& aJsonPath, Scene& outScene)
{
	ThreadPool::Enqueue([aJsonPath, &outScene]() 
		{
			LevelImporter::LoadLevel(aJsonPath, outScene); 
		});
	return true;
}
bool LevelImporter::LoadLevelByName(const std::string& aName, Scene& outScene)
{
	if (LevelImporter::myLevels.contains(aName))
	{
		LoadLevelAsync(LevelImporter::myLevels[aName], outScene);
		return true;
	}
	return false;
}
bool LevelImporter::LoadLevel(const std::string& aJsonPath, Scene& outScene)
{
	std::unique_lock mylock(outScene.myLoadingMutex);
	std::string pathString = Config::ResolveDataPath(aJsonPath).string();
	std::filesystem::path dataPath = pathString;
	if (!std::filesystem::exists(dataPath))
	{
		return false;
	}
	std::ifstream file(dataPath, std::ios::in);
	//std::cout << "Path" << path << std::endl;
	assert(file);
	nlohmann::json data;
	file >> data;

	file.close();

	LevelImporter::lastLoadedLevel = aJsonPath;


	//NAVMESH
	{
		std::string navMeshFBXPath = dataPath.string();
		size_t erasurePoint = navMeshFBXPath.find("_Level");
		navMeshFBXPath.erase(erasurePoint, navMeshFBXPath.size() - erasurePoint);
		navMeshFBXPath += "_NavMesh.fbx";

		if (std::filesystem::exists(navMeshFBXPath))
		{
			outScene.InitNavMesh(navMeshFBXPath);
		}
	}

	//MASTERMATERIALS

	const std::vector<std::string> blackListedMaterials{"WorldGridMaterial", "BasicShapeMaterial", "MI_Level1_Landscape", "MatineeCam_mat"};
	nlohmann::json& masterMaterials = data["MasterMaterials"];
	for (auto& material : masterMaterials)
	{
#ifdef _DEBUG
		if (std::find(blackListedMaterials.begin(), blackListedMaterials.end(), material["Name"].get<std::string>()) != blackListedMaterials.end())
			continue;
#endif // DEBUG
		MaterialDescription desc;
		desc.name = material["Name"].get<std::string>();
		desc.domain = static_cast<MaterialDomain>(material.value<unsigned>("Domain", 0));
		desc.shadingModel= static_cast<ShadingModel>(material.value<unsigned>("ShadingModel", 1));
		desc.blendMode = static_cast<BlendMode>(material.value<unsigned>("BlendMode", 0));
		desc.materialShaderCode = desc.name + ".hlsli";

		Engine::assetLibrary->CreateMaterial(desc);
	}


	//ACTORS
	nlohmann::json& actorsArray = data["Actors"];
	for (auto& actor : actorsArray.items())
	{
		EntityHandle entityHandle = outScene.CreateEntity();
		nlohmann::json& componentsArray = actor.value()["Components"];
		nlohmann::json& customVariableData = actor.value()["Custom"];
		std::string actorName = actor.value()["Name"];

		CommonUtilities::Matrix4x4<float> transformMatrix = UnrealToCommonUtilitiesMatrix(actor.value()["Transform"]);
		*(entityHandle->GetTransform()) = transformMatrix;

		std::string actorArchetype = actor.value()["Archetype"];

		if (actorArchetype == "LandscapeStreamingProxy")
		{
			if (!LoadLandscape(actor.value(), entityHandle, dataPath))
			{
				LOG_ERROR("loading LandscapeStreamingProxy: {} has failed", actorName)
				//return false;
			}
			
		}

		if ( actorArchetype == "Landscape")
		{
			if (!LoadLandscape(actor.value(), entityHandle, dataPath))
			{
				LOG_ERROR("loading Landscape: {} has failed", actorName)
				//return false;
			}
			
		}


		for (auto& component : componentsArray.items())
		{
			//std::cout << "Type ID: " << component.value()["TypeID"].get<int>() << std::endl;

			ComponentType type = static_cast<ComponentType>(component.value()["TypeID"].get<unsigned>());
			nlohmann::json componentData = component.value();

			std::string componentName = componentData["Name"].get<std::string>();

			nlohmann::json test = actor.value()["Transform"];

			componentData["Transform"] = actor.value()["Transform"];


			switch (type)
			{
			case ComponentType::StaticMesh:
			{
				ComponentHandle<Geometry> geom = entityHandle->AddComponent<Geometry>();
				geom->Load(component.value());

				break;
			}
			case ComponentType::CharacterMesh: // TEMP: Think this should be good but not sure!!!
			{
				ComponentHandle<Geometry> geom = entityHandle->AddComponent<Geometry>();
				geom->Load(component.value());

				ComponentHandle<Animator> animator = entityHandle->AddComponent<Animator>();
				animator->Load(component.value());
				break;
			}
			case ComponentType::PointLight:
			{
				ComponentHandle<Light> light = entityHandle.Get()->AddComponent<Light>();
				light->Load(componentData);
				break;
			}
			case ComponentType::SpotLight:
			{
				ComponentHandle<Light> light = entityHandle.Get()->AddComponent<Light>();
				light->Load(componentData);
				break;
			}
			case ComponentType::DirLight:
			{
				ComponentHandle<Light> light = entityHandle.Get()->AddComponent<Light>();
				light->Load(componentData);
				break;
			}
			case ComponentType::SpringArmCamera:
			{
				ComponentHandle<SpringArmCameraController> camera = entityHandle.Get()->AddComponent<SpringArmCameraController>();
				if (customVariableData.contains("CameraFOV"))
				{
					camera->SetFOV(customVariableData["CameraFOV"].get<float>());
				}
				else
				{
					camera->SetFOV(60.f);
				}
				camera->Load(component.value());
				break;
			}
			case ComponentType::Custom:
				LoadCustomComponent(componentData, entityHandle);
				//assert(LoadCustomComponent(componentData, entityHandle));
				break;
			case ComponentType::CollisionComp:
			{
				CU::Vector3f bounds;
				const auto& boundsJson = componentData["Bounds"];
				bounds.z = boundsJson["x"].get<float>();
				bounds.x = boundsJson["y"].get<float>();
				bounds.y = boundsJson["z"].get<float>();

				outScene.DoStuffLater([entityHandle, bounds]() mutable {
					ComponentHandle<Rigidbody> rb  = entityHandle->AddComponent<Rigidbody>();
					BodyDescription desc;
					desc.userData = entityHandle.Get(); //this should be added automatically!
					desc.isKinematic = true;
					desc.position = entityHandle->GetTransform()->GetPosition();
					desc.rotation = entityHandle->GetTransform()->GetRotation();
					auto body = Engine::physicsWorld->CreateBody(desc);

					rb->bodyHandle = body;

					ShapeDescription shapeDesc;
					shapeDesc.density = 3.f;
					shapeDesc.userData = entityHandle.Get();
					shapeDesc.enableSensorEvents = true;
					shapeDesc.isSensor = true;
					shapeDesc.filter.categoryBits = CollisionLayer::TriggerBox;
					shapeDesc.filter.maskBits = CollisionLayer::Player;

					auto shape = rb->bodyHandle.CreateBox(shapeDesc, bounds);
					rb->shapes.push_back(shape);
					});
				break;
			}
			case ComponentType::Skylight:
			{
				std::shared_ptr<Texture> envMap;
				std::filesystem::path cubemapPath = component.value()["CubeMap"]["Path"].get<std::string>();
				if (cubemapPath == "None")
				{
					LOG_ERROR("No Cube map for level {}, loading default", aJsonPath)
					envMap = Engine::assetLibrary->GetDefaultCubeMap();
				}
				else
				{
					cubemapPath = "Environment/Common/Cubemaps" / cubemapPath.filename();
					cubemapPath.replace_extension(".dds");
					envMap = Engine::assetLibrary->GetAsset<Texture>(cubemapPath.string());
				}

				outScene.myEnironmentMap = envMap;
				break;
			}
			case ComponentType::None:
				break;
			}

		}
	}
	return true;
}

bool LevelImporter::LoadCustomComponent(const nlohmann::json& aCustomComponent, const EntityHandle& aEntityHandle)
{
	std::string type = aCustomComponent["CustomType"].get<std::string>();

	if (type == "Pickup_C")
	{
		return true;
	}

	if (Component* component = Engine::componentRegistry->CreateComponent(type, aEntityHandle))
	{
		return component->Load(aCustomComponent);
	}

	return false;
}

CommonUtilities::Matrix4x4<float> LevelImporter::UnrealToCommonUtilitiesMatrix(CommonUtilities::Matrix4x4<float>& anUnrealMatrix)
{
	CommonUtilities::Matrix4x4<float> matrixRotation;

	matrixRotation[0][0] = anUnrealMatrix[1][0];
	matrixRotation[0][1] = anUnrealMatrix[1][1];
	matrixRotation[0][2] = anUnrealMatrix[1][2];

	matrixRotation[1][0] = anUnrealMatrix[2][0];
	matrixRotation[1][1] = anUnrealMatrix[2][1];
	matrixRotation[1][2] = anUnrealMatrix[2][2];

	matrixRotation[2][0] = anUnrealMatrix[0][0];
	matrixRotation[2][1] = anUnrealMatrix[0][1];
	matrixRotation[2][2] = anUnrealMatrix[0][2];

	CommonUtilities::Matrix4x4<float> returnMatrix;

	returnMatrix[0][0] = matrixRotation[0][1];
	returnMatrix[1][0] = matrixRotation[1][1];
	returnMatrix[2][0] = matrixRotation[2][1];

	returnMatrix[0][1] = matrixRotation[0][2];
	returnMatrix[1][1] = matrixRotation[1][2];
	returnMatrix[2][1] = matrixRotation[2][2];

	returnMatrix[0][2] = matrixRotation[0][0];
	returnMatrix[1][2] = matrixRotation[1][0];
	returnMatrix[2][2] = matrixRotation[2][0];

	returnMatrix[3][0] = anUnrealMatrix[3][1];
	returnMatrix[3][1] = anUnrealMatrix[3][2];
	returnMatrix[3][2] = anUnrealMatrix[3][0];

	return returnMatrix;
}

CommonUtilities::Matrix4x4<float> LevelImporter::UnrealToCommonUtilitiesMatrix(const nlohmann::json& aJsonTransform)
{
	CommonUtilities::Matrix4x4<float> unrealMatrix;

	int jsonIndex = 0;

	for (auto& component : aJsonTransform.items())
	{
		int row = jsonIndex / 4 + 1;
		int col = jsonIndex % 4 + 1;

		unrealMatrix(row, col) = component.value().get<float>();

		jsonIndex++;
	}

	return UnrealToCommonUtilitiesMatrix(unrealMatrix);
}


std::filesystem::path LevelImporter::RemoveGameFromPath(const std::filesystem::path& aPath)
{
	std::filesystem::path result;

	int skipped = 0;
	for (const auto& part : aPath)
	{
		if (skipped < 2)
		{
			++skipped;
			continue;
		}
		result /= part;
	}
	return result;
}
