#include "Engine.pch.h"
#include "MeshEffect.h"

#include <Misc/JsonHelpers.h>
#include <Scene/Entity.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Engine.h>
#include <Engine/ResourceSystem/AssetLibrary.h>
#include <CommonUtilities/StringHelpers.h>
#include <CommonUtilities/FileWatcher/FileWatcher.h>

using namespace CommonUtilities;

std::unordered_map<std::string, nlohmann::json*> locMeshEffectes;

bool MeshEffect::GetMeshEffectJsonData(const std::string& aName, nlohmann::json** outData)
{
	if (locMeshEffectes.contains(aName))
	{
		
		*outData = locMeshEffectes.at(aName);
		return true;
	}
	return false;
}

void MeshEffectCallback(std::string aPath, FileEventType aType)
{ 
	aType;
	std::filesystem::path path(aPath);
	std::ifstream file(path, std::ios::in);
	nlohmann::json* data = new nlohmann::json();
	try
	{
		std::string name = path.stem().string();
		str::ToLower(name);
		file >> *data;
		//*data = nlohmann::json::parse(file);
		locMeshEffectes[name] = data;
	}
	catch (nlohmann::json::parse_error& ex)
	{
		delete data;
		LOG("Error name {} what {}", ex.what());
		LOG("LoadMeshEffectes error at byte {} in {}", ex.byte, aPath);
	}
	catch (std::exception& ex)
	{
		delete data;
		LOG("Error name {} what {}", ex.what());
		LOG("LoadMeshEffectes error in {}", aPath);
	}
	file.close();
}

void MeshEffect::LoadMeshEffectes()
{
	namespace fs = std::filesystem;
	auto path = Config::ResolveDataPath("");
	for (const auto& entry : fs::recursive_directory_iterator(path)) {
		
		if (!entry.is_regular_file()) continue;
		std::string name = entry.path().stem().string();
		str::ToLower(name);
		if (name.starts_with("fxf_")) //effects MeshEffect
		{
			std::ifstream file(entry.path(), std::ios::in);
			nlohmann::json* data = new nlohmann::json();
			try
			{
				file >> *data;
				//*data = nlohmann::json::parse(file);
				locMeshEffectes[name] = data;
				if(ANY_DEBUG)
				{
					FileWatcher::Get().AddFile(entry.path().generic_string(), &MeshEffectCallback);
				}
			}
			catch (nlohmann::json::parse_error& ex)
			{
				delete data;
				LOG("Error name {} what {}", ex.what());
				LOG("LoadMeshEffectes error at byte {} in {}",  ex.byte, entry.path().string());
			}
			catch (std::exception& ex)
			{
				delete data;
				LOG("Error name {} what {}", ex.what());
				LOG("LoadMeshEffectes error in {}", entry.path().string());
			}
			file.close();


		}

	}
}



void MeshEffect::Init()
{
	

}

void MeshEffect::Start()
{


}

void MeshEffect::Update(const float aDeltaTime)
{
	myLifeTime += aDeltaTime;
	if (myLifeTime > myLifeTimeTotal)
	{
		if (myDestroyOnFinish)
		{
			GetEntity()->Destroy();
			return;
		}
		myLifeTime = 0;
	}

	for (const auto& materialInstance: myMaterials)
	{
		materialInstance->SetValue<float>("MB_Lifetime", Mathf::Clamp01(myLifeTime / myLifeTimeTotal));
	}

}

void MeshEffect::DrawGizmos()
{

}

bool MeshEffect::Load(const nlohmann::json& someData)
{
	auto geom = GetEntity()->AddComponent<Geometry>();

	//TODO ptind some helpfull messages if assets are missing/wrong pafs
	geom->mesh = Engine::assetLibrary->GetAsset<Mesh>(someData.value<std::string>("Mesh", ""));

	//myMaterials.resize(geom->mesh->GetNumElements());

	if (someData.contains("Materials"))
	{
		for (std::string materialName:someData["Materials"])
		{
			auto material = Engine::assetLibrary->GetAsset<Material>(materialName);
			myMaterials.push_back(material);
		}
	}

	if (myMaterials.empty())
	{
		auto material = Engine::assetLibrary->GetAsset<Material>(someData.value<std::string>("Material", ""));
		myMaterials.push_back(material);
	}


	myLifeTimeTotal = someData.value<float>("Lifetime", 1.f);
	float vectorRawData[3];
	nlohmann::from_json(someData["Position"], vectorRawData);
	geom->transform.myPosition = vectorRawData;
	nlohmann::from_json(someData["Rotation"], vectorRawData);
	geom->transform.myRotation = Quaternion::FromEulerXYZ(vectorRawData[0] * Mathf::DegToRad, vectorRawData[1] * Mathf::DegToRad, vectorRawData[2] * Mathf::DegToRad);
	nlohmann::from_json(someData["Scale"], vectorRawData);
	geom->transform.myScale = vectorRawData;
	myLifeTime = 0;
	myDestroyOnFinish = someData.value<float>("DestroyOnFinish", true);
	//if (someData.contains("shaderParams"))
	//{
	//	for (const auto& shaderParam:someData["shaderParams"])
	//	{
	//		std::string paramName = shaderParam.value<std::string>("name","parameter name not set");
	//		auto paramInfo = material->GetParameterByName(paramName);
	//		if (paramInfo == nullptr)
	//		{
	//			LOG("MeshEffect: Parameter {} not found in {}", paramName, material->GetName());
	//			continue;
	//		}
	//		//if (someData.contains("value"))
	//		switch (paramInfo->type)
	//		{
	//			case MaterialParameterType::Float:
	//			{
	//				float value = shaderParam.value("value", 0.0f);
	//				material->SetValue(paramName, value);
	//				break;
	//			}
	//			case MaterialParameterType::Float2:
	//			{
	//				Vector2f value = shaderParam.value("value", Vector2f());
	//				material->SetValue(paramName, value);
	//				break;
	//			}
	//			case MaterialParameterType::Float3:
	//			{
	//				Vector3f value = shaderParam.value("value", Vector3f());
	//				material->SetValue(paramName, value);
	//				break;
	//			}
	//			case MaterialParameterType::Float4:
	//			{
	//				Vector4f value = shaderParam.value("value", Vector4f());
	//				material->SetValue(paramName, value);
	//				break;
	//			}
	//			case MaterialParameterType::Int:
	//			{
	//				int value = shaderParam.value("value", 0);
	//				material->SetValue(paramName, value);
	//				break;
	//			}
	//		default:
	//			LOG("MeshEffect: Parameter type {} not supported", paramName)
	//			break;
	//		}
	//			
	//		
	//	}
	//}





	for (size_t i = 0; i < geom->mesh->GetNumElements(); i++)
	{
		if (i < myMaterials.size())
		{
			myMaterials[i] = MaterialInstance::Create("MeshEffectInstance", myMaterials[i]);
		}
		else
		{
			myMaterials.push_back(myMaterials[0]); //is this stupit, no all instances will be the same instance?
		}
		myMaterials[i]->SetValue<float>("MB_Lifetime", 0);
		geom->AddMaterial(i, myMaterials[i]);
	}



	return true;
}
