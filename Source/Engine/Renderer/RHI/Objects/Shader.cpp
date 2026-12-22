#include <Engine.pch.h>
#include "Shader.h"

Shader::Shader() = default;
Shader::~Shader() = default;

const uint8_t* Shader::GetDataPtr() const
{
	return myBlob ? static_cast<uint8_t*>(myBlob->GetBufferPointer()) : nullptr;
}
size_t Shader::GetDataSize() const
{
	return myBlob ? static_cast<size_t>(myBlob->GetBufferSize()) : 0;
}