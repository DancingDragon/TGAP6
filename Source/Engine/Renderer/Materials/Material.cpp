#include <Engine.pch.h>
#include "Material.h"
#include <ranges>
#include <StringHelpers.h>

bool Material::IsMaterialDataDirty() const
{
    return false;
}

void Material::RefreshMaterialData() const
{
    //noop
}

const uint8_t* Material::GetParameterDataBlock() const
{
    return myData;
}

bool Material::HasParameters() const
{
    return !myParameters.empty();
}

const std::vector<MaterialParameterInfo>& Material::GetParameters() const
{
    return myParameters;
}

const MaterialParameterInfo* Material::GetParameterByIndex(unsigned aIndex) const
{
    if (myParameters.size() <= aIndex)
    {
        return nullptr;
    }
    return &myParameters[aIndex];
}

const MaterialParameterInfo* Material::GetParameterByName(const std::string& aName) const
{
    const auto it = myParameterNameToIndex.find(aName);
    if (it != myParameterNameToIndex.end())
    {
        return  &myParameters[it->second];
    }
    return nullptr;
}


unsigned Material::GetTextureSlotByName(const std::string& aName) const
{
    std::string lowerName = aName;
    CommonUtilities::str::ToLower(lowerName);

    auto it = myTextureSlotNameToIndex.find(lowerName);
    if (it == myTextureSlotNameToIndex.end())
    {
        return std::numeric_limits<unsigned>::max();
    }
    return it->second;
}

bool Material::SetTexture(const std::string& aName, const std::shared_ptr<Texture>& aTexture)
{
    unsigned slot = GetTextureSlotByName(aName);
    return SetTexture(slot, aTexture);
}

bool Material::SetTexture(unsigned aSlot, const std::shared_ptr<Texture>& aTexture)
{
    if (aSlot >= MAX_MATERIAL_TEXTURE_COUNT)
    {
        return false;
    }

    myTextures[aSlot] = aTexture;
    return true;
}

std::shared_ptr<Texture> Material::GetTexture(const std::string& aName) const
{
    unsigned slot = GetTextureSlotByName(aName);
    return GetTexture(slot);
}

std::shared_ptr<Texture> Material::GetTexture(unsigned aSlot) const
{
    if (aSlot >= MAX_MATERIAL_TEXTURE_COUNT)
    {
        return nullptr;
    }
    return myTextures[aSlot];
}

bool Material::SetRawParameterValue(const MaterialParameterInfo& aParamInfo, const void* aPtr, size_t aSize)
{
    if (aParamInfo.offset + aParamInfo.size > MATERIAL_BUFFER_SIZE || aParamInfo.size > aSize)
    {
        return false;
    }
    std::memcpy(myData + aParamInfo.offset, aPtr, aParamInfo.size);
    return true;
}


//bool MaterialInstance::IsMaterialDataDirty() const
//{
//    return myIsDirty || myParentMaterial->IsMaterialDataDirty();
//}

#include <Engine/Engine.h>
#include <ResourceSystem/AssetLibrary.h>
std::shared_ptr<MaterialInstance> MaterialInstance::Create(std::string_view aName, const std::shared_ptr<MaterialInterface>& aMaterialInterface)
{
    std::shared_ptr<MaterialInstance> instance = std::make_shared<MaterialInstance>();
    instance->myParentMaterial = aMaterialInterface;
    if (!instance->myParentMaterial)
        assert(false);

    std::memcpy(instance->myData, aMaterialInterface->GetParameterDataBlock(), MATERIAL_BUFFER_SIZE);

    instance->myOverriddenParams.resize(aMaterialInterface->GetParameters().size());
    instance->myIsDirty = true;

    instance->myName = aName;
    Engine::assetLibrary->StoreAsset<MaterialInstance>(std::string(aName), instance);
    return instance;
}

void MaterialInstance::RefreshMaterialData() const
{
    if (myParentMaterial->IsMaterialDataDirty())
    {
        //
        std::vector<MaterialParameterInfo> overridenParams;
        overridenParams.reserve(myOverriddenParams.size());
        for (size_t i = 0; i < myOverriddenParams.size(); i++)
        {
            if (!myOverriddenParams[i])
            {
                continue;
            }

            overridenParams.emplace_back(*GetParameterByIndex(static_cast<unsigned>(i)));
        }

        alignas(16) uint8_t settingsCache[MATERIAL_BUFFER_SIZE];
        std::memcpy(settingsCache, myData, MATERIAL_BUFFER_SIZE);

        myParentMaterial->RefreshMaterialData();

        std::memcpy(myData, myParentMaterial->GetParameterDataBlock(), MATERIAL_BUFFER_SIZE);

        for (const auto& overridenParam : overridenParams)
        {
            if (const MaterialParameterInfo* info = GetParameterByName(overridenParam.name))
            {
                uint8_t* srcPtr = settingsCache + overridenParam.offset;
                uint8_t* dstPtr = myData + overridenParam.offset;
                std::memcpy(dstPtr, srcPtr, overridenParam.size);
            }
        }
    }

    myIsDirty = false;
}

unsigned MaterialInstance::GetTextureSlotByName(const std::string& aName) const
{
    return myParentMaterial->GetTextureSlotByName(aName);
}

bool MaterialInstance::SetTexture(const std::string& aName, const std::shared_ptr<Texture>& aTexture)
{
    unsigned slot = GetTextureSlotByName(aName);
    return SetTexture(slot, aTexture);
}

bool MaterialInstance::SetTexture(unsigned aSlot, const std::shared_ptr<Texture>& aTexture)
{
    if (aSlot >= MAX_MATERIAL_TEXTURE_COUNT)
    {
        return false;
    }

    myTextures[aSlot] = aTexture;
    return true;
}

std::shared_ptr<Texture> MaterialInstance::GetTexture(const std::string& aName) const
{
    unsigned slot = GetTextureSlotByName(aName);
    return GetTexture(slot);
}

std::shared_ptr<Texture> MaterialInstance::GetTexture(unsigned aSlot) const
{
    if (aSlot >= MAX_MATERIAL_TEXTURE_COUNT)
    {
        return nullptr;
    }

    if (!myTextures[aSlot].has_value())
    {
        return myParentMaterial->GetTexture(aSlot);
    }
    return myTextures[aSlot].value();
}

bool MaterialInstance::SetRawParameterValue(const MaterialParameterInfo& aParamInfo, const void* aPtr, size_t aSize)
{
    if (aParamInfo.offset + aParamInfo.size > MATERIAL_BUFFER_SIZE || aParamInfo.size > aSize)
    {
        return false;
    }
    std::memcpy(myData + aParamInfo.offset, aPtr, aParamInfo.size);

    myIsDirty = true;
    myOverriddenParams[aParamInfo.index] = true;
    return true;
}
