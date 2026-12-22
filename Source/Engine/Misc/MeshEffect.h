#pragma once
#include <Scene/Component.h>
#include <Renderer/Materials/Material.h>




class MeshEffect : public Component
{
public:
	static bool GetMeshEffectJsonData(const std::string& aName, nlohmann::json** outData);
	static void LoadMeshEffectes();
	void Init() override;
	void Start() override;
	void Update(const float aDeltaTime) override;
	void DrawGizmos() override;
	bool Load(const nlohmann::json& someData) override;
private:
	std::vector<std::shared_ptr<MaterialInterface>> myMaterials;
	float myLifeTime = 1;
	float myLifeTimeTotal = 1;
	bool myDestroyOnFinish = true;
};