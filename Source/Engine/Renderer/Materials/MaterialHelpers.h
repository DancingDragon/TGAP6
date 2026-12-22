#pragma once
// Include your Common Utilities Types here as needed
#include "CommonUtilities/Vector.hpp"
#include "CommonUtilities/Matrix.hpp"

enum class MaterialParameterType : uint8_t
{
	Unknown,
	Float, Float2, Float3, Float4,
	Int, Int2, Int3, Int4,
	Uint, Uint2, Uint3, Uint4,
	Bool, Float4x4
};

/**
 * Information about a Material Parameter found in the HLSL MaterialParametersBuffer
 */
struct MaterialParameterInfo
{
	std::string name;
	MaterialParameterType type = MaterialParameterType::Unknown;
	size_t offset = 0;
	size_t size = 0;
	size_t index = 0;
};


/**
 * TGA Material System.
 * Helper methods for material inner workings.
 */
namespace MaterialHelpers
{
	//MaterialParameterType HLSLTypeToMaterialParameterType(const std::string& aHLSLTypeName);

	/**
	 * Default Template for Type Traits.
	 * Helps identify what the C++ type T equals in HLSL.
	 * By default, this Template indicates an unsupported Type.
	 * @tparam T The C++ type to store Traits for.
	 */
	template<typename T>
	struct MaterialParameterTraits
	{
		static constexpr bool Supported = false;
		static bool IsA(const MaterialParameterInfo&) = delete;
	};

	/**
	 * Helper Macro that makes defining MaterialParameterTraits easier.
	 * Generates copies of the MaterialParameterTraits template with the
	 * supplied values and type.
	 * @param CppType The C++ Type we're defining Traits for.
	 * @param EnumType The MaterialParameterType enum value that equals the C++ type.
	 */
#define DECLARE_MATERIAL_PARAMETER_TRAIT(CppType, EnumType) \
	template<> struct MaterialParameterTraits<CppType> { \
		static constexpr bool Supported = true; \
		static bool IsA(const MaterialParameterInfo& aInfo) { \
			return aInfo.type == (EnumType) && aInfo.size == sizeof(CppType); \
		} \
	};

	 // Register the types I want to use in the MaterialParametersBuffer in HLSL.
	DECLARE_MATERIAL_PARAMETER_TRAIT(float, MaterialParameterType::Float);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector2f, MaterialParameterType::Float2);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector3f, MaterialParameterType::Float3);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector4f, MaterialParameterType::Float4);
	DECLARE_MATERIAL_PARAMETER_TRAIT(int, MaterialParameterType::Int);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector2i, MaterialParameterType::Int2);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector3i, MaterialParameterType::Int3);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector4i, MaterialParameterType::Int4);
	DECLARE_MATERIAL_PARAMETER_TRAIT(unsigned, MaterialParameterType::Uint);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector2u, MaterialParameterType::Uint2);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector3u, MaterialParameterType::Uint3);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Vector4u, MaterialParameterType::Uint4);
	DECLARE_MATERIAL_PARAMETER_TRAIT(bool, MaterialParameterType::Bool);
	DECLARE_MATERIAL_PARAMETER_TRAIT(CommonUtilities::Matrix4f, MaterialParameterType::Float4x4);
}