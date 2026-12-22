#include "Engine.pch.h"
#include "ParticleSystem.h"
#include <Config/Config.h>
#include <Scene/Entity.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Engine.h>
#include <Engine/ResourceSystem/AssetLibrary.h>
#include <CommonUtilities/StringHelpers.h>
#include <Misc/JsonHelpers.h>
#include <CommonUtilities/Vector2.hpp>

using namespace CommonUtilities;

std::unordered_map<std::string, nlohmann::json*> locParticleSystemData;
//std::unordered_map<std::string, nlohmann::json*> locParticleEmittersData;
//aaahtgfssghfgfsghfs

std::unordered_map<std::string, ParticleEmitterDescription*> locParticleEmitterDescriptions;

//bool ParticleSystem::GetParticleEmitterJsonData(const std::string& aName, nlohmann::json** outData)
//{
//	if (locParticleEmittersData.contains(aName))
//	{
//		*outData = locParticleEmittersData.at(aName);
//		return true;
//	}
//	return false;
//}


bool ParticleSystem::GetParticleSystemJsonData(const std::string& aName, nlohmann::json** outData)
{
	if (locParticleSystemData.contains(aName))
	{
		*outData = locParticleSystemData.at(aName);
		return true;
	}
	return false;
}

void ParticleSystem::LoadParticleSystemsData()
{
	namespace fs = std::filesystem;
	auto path = Config::ResolveDataPath("");
	for (const auto& entry : fs::recursive_directory_iterator(path)) {

		if (!entry.is_regular_file()) continue;
		//can early out if not .json also
		std::string name = entry.path().stem().string();
		str::ToLower(name);
		if (name.starts_with("pe_"))
		{
			std::ifstream file(entry.path(), std::ios::in);
			nlohmann::json* data = new nlohmann::json();
			try
			{
				file >> *data;
				//*data = nlohmann::json::parse(file);
				//locParticleEmittersData[name] = data;
				const auto& aData = *data;
				//this load one emitter 

				ParticleEmitterDescription* emitterDesc = new ParticleEmitterDescription();


				emitterDesc->name = name;
				ParticleEmitterDescription& eDesc = *emitterDesc; //for name purposes
				try
				{
				


					eDesc.emitterSize = aData.value<Vector3f>("emitterSize", { 100,100,100 });

					if (aData.contains("size"))
					{
						Vector2f size = aData["size"];
						eDesc.size.AddKey(size, 0);
						eDesc.size.AddKey(size, 1);
					}
					else if (aData.contains("sizeCurve"))
					{
						eDesc.size = aData["sizeCurve"];
					}
					else
					{
						Vector2f size{ 100,100 };
						eDesc.size.AddKey(size, 0);
						eDesc.size.AddKey(size, 1);
					}
	


					eDesc.channelMask = aData.value<Vector4f>("channelMask", { 1,1,1,1 });
			
					if (aData.contains("color"))
					{
						Vector4f color = aData["color"];
						eDesc.color.AddKey(color, 0);
						eDesc.color.AddKey(color, 1);
					}
					else if (aData.contains("colorCurve"))
					{
						eDesc.color = aData["colorCurve"];
					}
					else
					{

					}

					if (aData.contains("angle"))
					{
						float angle = static_cast<float>(aData.value("angle", 0 ));
						eDesc.angle.AddKey(angle, 0);
						eDesc.angle.AddKey(angle, 1);
					}
					else if (aData.contains("angleCurve"))
					{
						eDesc.angle = aData["angleCurve"];
						for (auto& keyValue : eDesc.angle.values)
						{
							keyValue.value *= Mathf::DegToRad;
						}
					}
					
					eDesc.spawnRate = aData.value<float>("spawnRate", 1);
					eDesc.velocity = aData.value<Vector3f>("velocity", { 0,110,0 });
					eDesc.gravityMultiplier = aData.value<float>("gravityMultiplier", 0);
					eDesc.burstCount = aData.value<int>("burstCount", 0);
					float totalLifetime = aData.value<float>("totalLifetime", 5);
					eDesc.particleLifetimeMin = aData.value<float>("particleLifetimeMin", totalLifetime);
					eDesc.particleLifetimeMax = aData.value<float>("particleLifetimeMax", totalLifetime);

					if (eDesc.particleLifetimeMin > eDesc.particleLifetimeMax)
					{
						std::swap(eDesc.particleLifetimeMin, eDesc.particleLifetimeMax);
					}

					for (const auto& tex : aData["textures"])
					{
						std::string texpath = tex.value("path","");
						std::shared_ptr<Texture> texture = Engine::assetLibrary->GetAsset<Texture>(texpath);
						if (tex.contains("slot"))
						{
							unsigned slot = tex["slot"];
							eDesc.textures.insert({ slot, texture });
						}
						// if texture name in shader we need a name to slot map ans save the name in textures map
						// 
						//if (tex.contains("name"))
						//{

						//	std::string texName = tex["name"];
						//	material
						//	eDesc.textures.insert({ slot, texture });
						//}

					}
					eDesc.vertexShaderPath = aData.value<std::string>("vertexShader", "Particles/Particle_VS.hlsl");
					eDesc.geometryShaderPath = aData.value<std::string>("geometryShader", "Particles/Particle_GS.hlsl");
					eDesc.pixelShaderPath = aData.value<std::string>("pixelShader", "Particles/Particle_PS.hlsl");

				}
				catch (nlohmann::json::parse_error& e)
				{
					LOG_ERROR("Load particle system parse error {}", e.what());
				
				}
				catch (std::exception& e)
				{
					LOG_ERROR("Load particle system error {}", e.what());
				
				}

				//too avoid memory leaks and breaking on reloads
				if (locParticleEmitterDescriptions.contains(name))
				{
					delete locParticleEmitterDescriptions.at(name);
				}

				locParticleEmitterDescriptions[name] = emitterDesc;

			}
			catch (nlohmann::json::parse_error& ex)
			{
				delete data;
				LOG("Error name {} what {}", name, ex.what());
				LOG("LoadParticleSystemsData error at byte {} in {}", ex.byte, entry.path().string());
			}
			catch (std::exception& ex)
			{
				delete data;
				LOG("Error name {} what {}", ex.what());
				LOG("LoadParticleSystemsData error in {}", entry.path().string());
			}
			file.close();


		}
		else if (name.starts_with("ps_"))
		{
			std::ifstream file(entry.path(), std::ios::in);
			nlohmann::json* data = new nlohmann::json();
			try
			{
				file >> *data;
				//*data = nlohmann::json::parse(file);
				//data->insert<std::string>("debug_name", name);
				locParticleSystemData[name] = data;
			}
			catch (nlohmann::json::parse_error& ex)
			{
				delete data;
				LOG("Error name {} what {}", ex.what());
				LOG("LoadParticleSystemsData error at byte {} in {}", ex.byte, entry.path().string());
			}
			catch (std::exception& ex)
			{
				delete data;
				LOG("Error name {} what {}", ex.what());
				LOG("LoadParticleSystemsData error in {}", entry.path().string());
			}
			file.close();

		}
	}
}

void ParticleSystem::Init()
{
}

void ParticleSystem::Start()
{

}

void ParticleSystem::Update(const float aDeltaTime)
{
	for (auto& emitter : myEmitters)
	{
		emitter.Update(aDeltaTime);
	}
}

void ParticleSystem::DrawGizmos()
{
	Vector3f pos = GetEntity()->GetTransform()->GetPosition();
	Engine::renderer->DrawSphere(pos, 100, {1,0,1,1});

	for (auto& emitter : myEmitters)
	{
		for (const auto& particle : emitter.particles)
		{
			Engine::renderer->DrawSphere(particle.position.ToXYZ() + pos, 23, {1,1,0,1});
		}
		//todo acuallt turn into world space...
		Engine::renderer->DrawAABB(emitter.bounds.GetMin() + pos, emitter.bounds.GetMax() + pos , {0,1,1,1});
	}


}

bool ParticleSystem::Load(const nlohmann::json& aData)
{
	for (const auto& emitters : aData["emitters"])
	{
		std::string name = emitters.value<std::string>("name", "");
		if (locParticleEmitterDescriptions.contains(name))
		{
			AddEmitter(locParticleEmitterDescriptions.at(name));
		}
		else
		{
			LOG("ParticleSystem: Emitter not found {}", name);
		}
	}

	return true;
}

bool ParticleSystem::AddEmitter(ParticleEmitterDescription* aDesc)
{
	ParticleEmitter emitter;
	myEmitters.push_back(emitter);
	myEmitters.back().Init(aDesc);
	return true;
}
