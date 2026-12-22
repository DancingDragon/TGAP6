#pragma once
#include <cstdint>
#include "../RHIStructs.h"
#include <wrl/client.h>

struct ID3D10Blob;
using ID3DBlob = ID3D10Blob;

class Shader
{
	friend class RHI;
public:
	Shader();
	~Shader();
	ShaderType GetShaderType() const { return myType; }
	const uint8_t* GetDataPtr() const;
	size_t GetDataSize() const;
private:
	Microsoft::WRL::ComPtr<ID3DBlob> myBlob;
	ShaderType myType = ShaderType::Unknown;
};