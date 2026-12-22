#pragma once
#include <string>
#include <wrl/client.h>
#include <Vector4.hpp>

enum class SamplerFilterMode : uint8_t
{
	Point = 0,
	Linear = 20,
	Trilinear = 21,
	Anisotropic = 85,
	ComparisonLinearPoint = 148
};

enum class SamplerAddressMode : uint8_t
{
	Wrap = 1,
	Mirror = 2,
	Clamp = 3,
	Border = 4,
};

enum class SamplerCompareFunc : uint8_t
{
	Never = 1,
	Less = 2,
	Equal = 3,
	LessEqual = 4,
	Greater = 5,
	NotEqual = 6,
	GreaterEqual = 7,
	Always = 8
};

struct SamplerDescription
{
	std::string name;
	SamplerFilterMode filterMode = SamplerFilterMode::Trilinear;
	SamplerAddressMode addressMode = SamplerAddressMode::Wrap;
	SamplerCompareFunc compareFunc = SamplerCompareFunc::Never;
	CommonUtilities::Vector4f borderColor{ 1,1,1,1 };
};

struct ID3D11SamplerState;

class Sampler
{
	friend class RHI;
	friend class GraphicsCommandList;
public:
	Sampler();
	~Sampler();
private:
	Microsoft::WRL::ComPtr<ID3D11SamplerState> mySampler;
	SamplerDescription myDescription;
};

