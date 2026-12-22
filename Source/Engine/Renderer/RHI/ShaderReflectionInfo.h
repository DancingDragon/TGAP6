#pragma once
#include <string>
#include <vector>
#include <unordered_map>

enum class ShaderVariableType
{
	Unknown,
	Float, Float2, Float3, Float4,
	Uint, Uint2, Uint3, Uint4,
	Int, Int2, Int3, Int4,
	Bool, Float4x4

};

enum class ShaderBindingType
{
	Unknown,
	ConstantBuffer,
	Texture,
	Sampler,
};

struct ShaderReflectionInfo
{
	static constexpr unsigned DEFAULT_VALUE_SIZE = 64;

	struct ConstantBufferInfo
	{
		struct MemberInfo
		{
			std::string name;
			ShaderVariableType type;
			size_t size;
			size_t offset;
			uint8_t defaultValue[DEFAULT_VALUE_SIZE]{};
		};

		std::string name;
		size_t size;
		unsigned slot;

		std::vector<MemberInfo> members;
		std::unordered_map<std::string, size_t> memberNameToIndex;
	};

	std::vector<ConstantBufferInfo> constantBuffers;
	std::unordered_map<std::string, size_t> constantBufferNameToIndex;

	struct BindingInfo
	{
		std::string name;
		ShaderBindingType type;
		unsigned slot;
		unsigned count;
	};

	std::vector<BindingInfo> bindings;
	std::unordered_map<std::string, size_t> bindingNameToIndex;
};

struct ShaderReflector {
	static bool Reflect(const uint8_t* aData, size_t aDataSize, ShaderReflectionInfo& outShaderReflectionInfo);
};