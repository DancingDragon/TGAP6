#pragma once
#include <CommonUtilities/Transform.h>
#include <vector>
#include <memory>
#include <Renderer/Materials/MaterialInterface.h>
#include <IdPool.h>
#include <Scene/Component.h>

class Mesh;

struct Geometry : public Component
{
	static const CommonUtilities::Matrix4f IdentitySkeleton[128];

	virtual ~Geometry() override;

	Transform transform; //maybe just the Matrix??
	std::shared_ptr<Mesh> mesh;
	std::vector<std::shared_ptr<MaterialInterface>> materials;
	unsigned renderLayers = static_cast<unsigned>(-1);
	bool castShadow = true;
	bool isVisible = false;
	CommonUtilities::Matrix4f* animationData = nullptr;
	int animationDataId = 0; // dont change this! 
	const CommonUtilities::Matrix4f* GetAnimationData() const { return animationData; }
	//CommonUtilities::Matrix4f* myAnimationData = nullptr;
	void AddMaterial(unsigned aSlot, const std::shared_ptr<MaterialInterface>& aMaterial);
	MaterialInterface* GetMaterial(int aElementIndex);

	bool Load(const nlohmann::json& someData) override;
	bool Load(const std::string& aFBXPath, const CommonUtilities::Matrix4f& aTransformMatrix);

	void SetVisible(bool aIsVisible) { isVisible = aIsVisible; }
	bool GetVisible() const { return  isVisible; };

	CommonUtilities::Vector4f GetBoundingSphereWorldSpace() const;
	CommonUtilities::Matrix4f GetObjectToWorldMatrix() const;
};