#include <Engine.pch.h>
#include "ShaderReflectionInfo.h"
#include <d3dcompiler.h>
#include <cassert>
#include <format>
#include <Logger.h>
using namespace Microsoft::WRL;

ShaderBindingType TranslateShaderBindingType(const D3D_SHADER_INPUT_TYPE& aType)
{
	switch (aType)
	{
	case D3D_SIT_CBUFFER:
		return ShaderBindingType::ConstantBuffer;
	case D3D_SIT_SAMPLER:
		return ShaderBindingType::Sampler;
	case D3D_SIT_TEXTURE:
		return ShaderBindingType::Texture;
	//case D3D_SIT_TEXTURE:
	//	return ShaderBindingType::Texture;
	default:
		//assert(false);
		return ShaderBindingType::Unknown;
	}
}

std::string DeriveHLSLType(const D3D11_SHADER_TYPE_DESC& aTypeDesc)
{
	std::string typeString;
	switch (aTypeDesc.Type)
	{
	case D3D_SVT_FLOAT:
		typeString += "float";
		break;
	case D3D_SVT_UINT:	
		typeString += "uint";
		break;
	case D3D_SVT_INT:
		typeString += "int";
		break;
	case D3D_SVT_BOOL:
		typeString += "bool";
		break;
	case D3D_SVT_DOUBLE:
		typeString += "double";
		break;
	default:
		assert(false);
	}

	switch (aTypeDesc.Class)
	{
	case D3D_SVC_MATRIX_COLUMNS:
		typeString += std::format("{}x{}", aTypeDesc.Columns, aTypeDesc.Rows);
		break;
	case D3D_SVC_MATRIX_ROWS:
		typeString += std::format("{}x{}", aTypeDesc.Rows, aTypeDesc.Columns);
		break;
	case D3D_SVC_VECTOR:
		typeString += std::format("{}", aTypeDesc.Columns);
		break;
	case D3D_SVC_SCALAR:
		// Scalar is just a single so no change.
		break;
	default:
		assert(false);
	}

	return typeString;
}


//maybe move this out as teacher did??
ShaderVariableType HLSLTypeToMaterialParameterType(const std::string& aHLSLTypeName)
{
	static std::unordered_map<std::string, ShaderVariableType> HLSLTypeToMaterialParameterType = {
		{ "bool",		ShaderVariableType::Int },
		{ "float",		ShaderVariableType::Float },
		{ "float2",		ShaderVariableType::Float2 },
		{ "float3",		ShaderVariableType::Float3 },
		{ "float4",		ShaderVariableType::Float4 },
		{ "int",		ShaderVariableType::Int },
		{ "int2",		ShaderVariableType::Int2 },
		{ "int3",		ShaderVariableType::Int3 },
		{ "int4",		ShaderVariableType::Int4 },
		{ "uint",		ShaderVariableType::Uint },
		{ "uint2",		ShaderVariableType::Uint2 },
		{ "uint3",		ShaderVariableType::Uint3 },
		{ "uint4",		ShaderVariableType::Uint4 },
		{ "float4x4",	ShaderVariableType::Float4x4 },
	};

	auto it = HLSLTypeToMaterialParameterType.find(aHLSLTypeName);
	if (it == HLSLTypeToMaterialParameterType.end())
	{
		return ShaderVariableType::Unknown;
	}

	return it->second;
}


void ReflectVariable(std::string_view aDomain, ID3D11ShaderReflectionType* aVarType, const D3D11_SHADER_VARIABLE_DESC* aVarDesc, const D3D11_SHADER_TYPE_DESC& aVarTypeDesc, ShaderReflectionInfo::ConstantBufferInfo& inoutBufferInfo, size_t& inoutOffset)
{

	if (aVarTypeDesc.Members > 0)
	{
		// This is a struct or class or similar. It has child members.
		for (UINT memberIndex = 0; memberIndex < aVarTypeDesc.Members; memberIndex++)
		{
			ID3D11ShaderReflectionType* memberType = aVarType->GetMemberTypeByIndex(memberIndex);

			D3D11_SHADER_TYPE_DESC memberTypeDesc = {};
			memberType->GetDesc(&memberTypeDesc);

			const std::string memberName = aVarType->GetMemberTypeName(memberIndex);
			const std::string memberDomain = aDomain.empty() ? memberName : std::string(aDomain) + "." + memberName;

			std::string typeString = DeriveHLSLType(memberTypeDesc);
			memberTypeDesc.Name = typeString.c_str();

			// To avoid weird things happening with structs fill in the name in the type desc. VA?
			if (memberTypeDesc.Name)
			{
				assert(typeString == memberTypeDesc.Name);
			}
			// Passing nullptr for Desc here since struct members are not allowed to have default values in HLSL.
			ReflectVariable(memberDomain, memberType, nullptr, memberTypeDesc, inoutBufferInfo, inoutOffset);
		}
	}
	else
	{
		ShaderReflectionInfo::ConstantBufferInfo::MemberInfo memberInfo;
		if (aDomain.starts_with("__"))
		{
			return;
		}
		memberInfo.name = aDomain;
		//LOG("  Member {}", memberInfo.name);
		std::string typeString = DeriveHLSLType(aVarTypeDesc);
		//LOG("	Type {}", typeString);

		memberInfo.type = HLSLTypeToMaterialParameterType(typeString);

		// To avoid weird things happening with structs fill in the name in the type desc. VA?
		// if name is what we want why do we do the DeriveHLSLType?? name already give that value?
		if (aVarTypeDesc.Name)
		{
			if (typeString != aVarTypeDesc.Name)
			{
				//LOG("Missmatch (dword my ass) typeString = {}, aVarTypeDesc.Name = {}", typeString,aVarTypeDesc.Name);
			}
			//assert(typeString == aVarTypeDesc.Name);
		}
		memberInfo.size = static_cast<size_t>(aVarTypeDesc.Rows * aVarTypeDesc.Columns) * sizeof(float);
		if (aVarDesc && aVarDesc->DefaultValue != nullptr)
		{
			memcpy_s(memberInfo.defaultValue, ShaderReflectionInfo::DEFAULT_VALUE_SIZE, aVarDesc->DefaultValue, aVarDesc->Size);
		}
		memberInfo.offset = inoutOffset;
		inoutOffset += memberInfo.size;

		inoutBufferInfo.memberNameToIndex.emplace(memberInfo.name, inoutBufferInfo.members.size());
		inoutBufferInfo.members.emplace_back(memberInfo);
	}
}


bool FillReflectionInfo(ComPtr<ID3D11ShaderReflection>& aShaderReflection, ShaderReflectionInfo& outShaderReflectionInfo)
{
	D3D11_SHADER_DESC shaderDesc{};
	aShaderReflection->GetDesc(&shaderDesc);

	//outReflectionInfo.Type = static_cast<ShaderType>(D3D11_SHVER_GET_TYPE(shaderDesc.Version));
	outShaderReflectionInfo.constantBuffers.reserve(shaderDesc.ConstantBuffers);
	outShaderReflectionInfo.bindings.reserve(shaderDesc.BoundResources);

	for (UINT cbufferIndex = 0; cbufferIndex < shaderDesc.ConstantBuffers; cbufferIndex++)
	{
		ShaderReflectionInfo::ConstantBufferInfo bufferInfo;
		ID3D11ShaderReflectionConstantBuffer* bufferRefl = aShaderReflection->GetConstantBufferByIndex(cbufferIndex);

		D3D11_SHADER_BUFFER_DESC cbufferDesc{};
		D3D11_SHADER_INPUT_BIND_DESC cbufferBindDesc{};

		HRESULT result = bufferRefl->GetDesc(&cbufferDesc);
		if (FAILED(result) || cbufferDesc.Name == 0)
		{
			LOG("Reflection fail...C++ odd {}", __FILE__);
			continue; //odd
		}
		aShaderReflection->GetResourceBindingDescByName(cbufferDesc.Name, &cbufferBindDesc);

		bufferInfo.name = cbufferDesc.Name;
		bufferInfo.size = cbufferDesc.Size;
		bufferInfo.slot = cbufferBindDesc.BindPoint;

		bufferInfo.members.reserve(cbufferDesc.Variables);
		bufferInfo.memberNameToIndex.reserve(cbufferDesc.Variables);

		//LOG("ConstantBuffer {}", bufferInfo.name);

		size_t offset = 0;
		for (UINT variableIndex = 0; variableIndex < cbufferDesc.Variables; variableIndex++)
		{
			ID3D11ShaderReflectionVariable* var = bufferRefl->GetVariableByIndex(variableIndex);

			D3D11_SHADER_VARIABLE_DESC varDesc{};
			var->GetDesc(&varDesc);

			ID3D11ShaderReflectionType* varType = var->GetType();

			D3D11_SHADER_TYPE_DESC varTypeDesc{};
			varType->GetDesc(&varTypeDesc);
			ReflectVariable(varDesc.Name, varType, &varDesc, varTypeDesc, bufferInfo, offset);
		}

		outShaderReflectionInfo.constantBufferNameToIndex.emplace(bufferInfo.name, static_cast<size_t>(cbufferIndex));
		outShaderReflectionInfo.constantBuffers.emplace_back(bufferInfo);
	}
	
	for (UINT bindingIndex = 0; bindingIndex < shaderDesc.BoundResources; bindingIndex++)
	{
		D3D11_SHADER_INPUT_BIND_DESC bindDesc = {};
		aShaderReflection->GetResourceBindingDesc(bindingIndex, &bindDesc);

		ShaderReflectionInfo::BindingInfo bindingInfo{};
		bindingInfo.name = bindDesc.Name;
		bindingInfo.type = TranslateShaderBindingType(bindDesc.Type);
		bindingInfo.slot = bindDesc.BindPoint;
		bindingInfo.count = bindDesc.BindCount;

		outShaderReflectionInfo.bindings.emplace_back(bindingInfo);
		outShaderReflectionInfo.bindingNameToIndex.emplace(bindingInfo.name, bindingIndex);
	}
	
	return true;
}


bool ShaderReflector::Reflect(const uint8_t* aData, size_t aDataSize, ShaderReflectionInfo& outShaderReflectionInfo)
{
	ComPtr<ID3D11ShaderReflection> shaderReflection;
	HRESULT reflectResult = D3DReflect(aData, aDataSize, IID_ID3D11ShaderReflection, reinterpret_cast<void**>(shaderReflection.GetAddressOf()));
	if (SUCCEEDED(reflectResult))
	{
		return FillReflectionInfo(shaderReflection, outShaderReflectionInfo);
	}
	return false;
}
