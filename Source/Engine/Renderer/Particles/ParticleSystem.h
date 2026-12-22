#pragma once
#include <Scene/Component.h> 
#include "ParticleEmitter.h"

class ParticleSystem : public Component
{
	friend class Renderer;
public:
	//static bool GetParticleEmitterJsonData(const std::string& aName, nlohmann::json** outData);
	static bool GetParticleSystemJsonData(const std::string& aName, nlohmann::json** outData);
	static void LoadParticleSystemsData();
	void Init() override;
	void Start() override;
	void Update(const float aDeltaTime) override;
	void DrawGizmos() override;
	bool Load(const nlohmann::json& aData) override;

	bool AddEmitter(ParticleEmitterDescription* aDesc);
private:
	std::vector<ParticleEmitter> myEmitters;

};