#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <memory>
#include <Renderer/RHI/RHIStructs.h>

#include "MaterialHelpers.h"

class PipelineStateObject;
class Texture;

/**
 * Which Domain this Material belongs to. Controls the Vertex type, Vertex Shader and Topology.
 */
enum class MaterialDomain : uint8_t
{
	Surface = 0,
	ScreenSurface,
	DeferredDecal,
	Font,
	None,
	// More to come
};

/**
 * The Shading Model of this Material. Controls the Pixel Shader.
 */
enum class ShadingModel : uint8_t
{
	Unlit = 0,
	Lit,
	UI,
	None,
};







class MaterialInterface
{
public:

	static constexpr unsigned MATERIAL_BUFFER_SIZE = 128;

	static constexpr unsigned MAX_MATERIAL_TEXTURE_COUNT = 16;

	MaterialInterface() = default;
	virtual ~MaterialInterface() = default;

	// No copying Materials
	MaterialInterface(const MaterialInterface&) = delete;
	MaterialInterface& operator=(const MaterialInterface&) = delete;

	// Move is OK!
	MaterialInterface(MaterialInterface&&) noexcept = default;
	MaterialInterface& operator=(MaterialInterface&&) noexcept = default;

	virtual std::string_view GetName() const = 0;

	virtual MaterialDomain GetDomain() const = 0;
	virtual ShadingModel GetShadingModel() const = 0;
	virtual BlendMode GetBlendMode() const = 0;

	virtual const PipelineStateObject& GetPipeline() const = 0;

	/**
	 * If True there has been changes to the C++ side MaterialParametersBuffer
	 * and you need to call RefreshMaterialData(). Bubbles upwards along Child-Parent relationships
	 * so that if a Parent MaterialParametersBuffer is Dirty we need to rebuild.
	 * @return True if the MaterialParametersBuffer has been changed since last call to RefreshMaterialData.
	 */
	virtual bool IsMaterialDataDirty() const = 0;

	/**
	 * Refreshes the MaterialParametersBuffer settings. Also asks our Parent, if there is one, for
	 * updated MaterialParametersBuffer settings.
	 * @return
	 */
	virtual void RefreshMaterialData() const = 0;

	/**
	 * Retrieves a pointer to the C++ MaterialParametersBuffer data.
	 */
	virtual const uint8_t* GetParameterDataBlock() const = 0;

	/**
	 * If this Material has any Parameters or not.
	 */
	virtual bool HasParameters() const = 0;

	/**
	 * Retrieve the list of Parameters for this Material.
	 */
	virtual const std::vector<MaterialParameterInfo>& GetParameters() const = 0;

	/**
	 * Retrieves a pointer to the MaterialParameterInfo based on the Parameter Index.
	 * @param aIndex The Index of the Parameter to retrieve info about or nullptr if Index is invalid.
	 */
	virtual const MaterialParameterInfo* GetParameterByIndex(unsigned aIndex) const = 0;

	/**
	 * Retrieves a pointer to the MaterialParameterInfo based on the Parameter Name.
	 * @param aName The Name of the Parameter to retrieve info about or nullptr if Name is invalid.
	 */
	virtual const MaterialParameterInfo* GetParameterByName(const std::string& aName) const = 0;


	virtual unsigned GetTextureSlotByName(const std::string& aName) const = 0;
	virtual bool SetTexture(const std::string& aName, const std::shared_ptr<Texture>& aTexture) = 0;
	virtual bool SetTexture(unsigned aSlot, const std::shared_ptr<Texture>& aTexture) = 0;
	virtual std::shared_ptr<Texture> GetTexture(const std::string& aName) const = 0;
	virtual std::shared_ptr<Texture> GetTexture(unsigned aSlot) const = 0;

	virtual bool SetRawParameterValue(const MaterialParameterInfo& aParamInfo, const void* aPtr, size_t aSize) = 0;

	

	template<typename T>
	bool SetValue(const std::string& aLabel, const T& aValue)
	{
		const MaterialParameterInfo* param = GetParameterByName(aLabel);
		if (!param)
		{
			return false;
		}

		assert(MaterialHelpers::MaterialParameterTraits<T>::IsA(*param));

		return SetRawParameterValue(*param, &aValue, sizeof(T));
	}

};