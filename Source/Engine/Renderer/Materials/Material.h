#pragma once
#include <assert.h>
#include <filesystem>
#include <unordered_map>
#include "MaterialInterface.h"
#include "../RHI/PipelineStateObject.h"
#include "../RHI/Objects/Texture.h"




struct MaterialDescription
{
	std::string name;

	MaterialDomain domain = MaterialDomain::None;
	ShadingModel shadingModel = ShadingModel::None;
	BlendMode blendMode = BlendMode::None;
	CullMode cullMode = CullMode::Back;

	std::filesystem::path materialShaderCode;
};

class Material : public MaterialInterface
{
	friend class Renderer;
public:

	std::string_view GetName() const override { return myDescription.name; }
	MaterialDomain GetDomain() const override { return myDescription.domain; }
	ShadingModel GetShadingModel() const override { return myDescription.shadingModel; }
	BlendMode GetBlendMode() const override { return myDescription.blendMode; }

	const PipelineStateObject& GetPipeline() const override { return myPipeline; }


	const MaterialDescription& GetMaterialDescription() const { return myDescription; }



	bool IsMaterialDataDirty() const override;
	void RefreshMaterialData() const override;

	const uint8_t* GetParameterDataBlock() const override;
	bool HasParameters() const override;
	const std::vector<MaterialParameterInfo>& GetParameters() const override;

	const MaterialParameterInfo* GetParameterByIndex(unsigned aIndex) const override;
	const MaterialParameterInfo* GetParameterByName(const std::string& aName) const override;

	unsigned GetTextureSlotByName(const std::string& aName) const override;
	bool SetTexture(const std::string& aName, const std::shared_ptr<Texture>& aTexture) override;
	bool SetTexture(unsigned aSlot, const std::shared_ptr<Texture>& aTexture) override;
	std::shared_ptr<Texture> GetTexture(const std::string& aName) const override;
	std::shared_ptr<Texture> GetTexture(unsigned aSlot) const override;

	bool SetRawParameterValue(const MaterialParameterInfo& aParamInfo, const void* aPtr, size_t aSize) override;

private:
#pragma warning( push )
#pragma warning(disable : 4324)
	alignas(16) mutable uint8_t myData[MATERIAL_BUFFER_SIZE]{};
#pragma warning( pop )

	std::vector<MaterialParameterInfo> myParameters;
	std::unordered_map<std::string, unsigned> myParameterNameToIndex;

	std::shared_ptr<Texture> myTextures[MAX_MATERIAL_TEXTURE_COUNT]{};
	std::unordered_map<std::string, unsigned> myTextureSlotNameToIndex;

	MaterialDescription myDescription;
	PipelineStateObject myPipeline;
	//std::string myName;

};

class MaterialInstance : public MaterialInterface
{
	friend class Renderer;
public:

	static std::shared_ptr<MaterialInstance> Create(std::string_view aName, const std::shared_ptr<MaterialInterface>& aMaterialInterface);

	std::string_view GetName() const override { return myName; }
	MaterialDomain GetDomain() const override { return myParentMaterial->GetDomain(); }
	ShadingModel GetShadingModel() const override { return myParentMaterial->GetShadingModel(); }
	BlendMode GetBlendMode() const override { return myParentMaterial->GetBlendMode(); }

	const PipelineStateObject& GetPipeline() const override { return myParentMaterial->GetPipeline(); }

	const uint8_t* GetParameterDataBlock() const override { return myData; }
	bool HasParameters() const override { return myParentMaterial->HasParameters(); }
	const std::vector<MaterialParameterInfo>& GetParameters() const override { return myParentMaterial->GetParameters(); }

	bool IsMaterialDataDirty() const override { return myIsDirty || myParentMaterial->IsMaterialDataDirty(); }
	void RefreshMaterialData() const override;
	const MaterialParameterInfo* GetParameterByIndex(unsigned aIndex) const override { return myParentMaterial->GetParameterByIndex(aIndex); }
	const MaterialParameterInfo* GetParameterByName(const std::string& aName) const override { return myParentMaterial->GetParameterByName(aName); }



	unsigned GetTextureSlotByName(const std::string& aName) const override;
	bool SetTexture(const std::string& aName, const std::shared_ptr<Texture>& aTexture) override;
	bool SetTexture(unsigned aSlot, const std::shared_ptr<Texture>& aTexture) override;
	std::shared_ptr<Texture> GetTexture(const std::string& aName) const override;
	std::shared_ptr<Texture> GetTexture(unsigned aSlot) const override;

	bool SetRawParameterValue(const MaterialParameterInfo& aParamInfo, const void* aPtr, size_t aSize) override;
private:


#pragma warning( push )
#pragma warning(disable : 4324)
	alignas(16) mutable uint8_t myData[MATERIAL_BUFFER_SIZE]{};
#pragma warning( pop )

	std::vector<MaterialParameterInfo> myParameters;
	std::unordered_map<std::string, unsigned> myParameterNameToIndex;

	std::optional<std::shared_ptr<Texture>> myTextures[MAX_MATERIAL_TEXTURE_COUNT]{};
	//std::unordered_map<std::string, unsigned> myTextureSlotNameToIndex;


	std::shared_ptr<const MaterialInterface> myParentMaterial;
	mutable bool myIsDirty = false;
	std::vector<bool> myOverriddenParams;

	std::string myName;
};