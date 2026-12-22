#pragma once
#include "RHIStructs.h"
#include <wrl/client.h>
#include <vector>
#include <string>


enum class FillMode
{
	Wireframe,
	Solid
};

enum class CullMode
{
	None,
	Front,
	Back
};

struct RasterizerStateDescription
{
	FillMode fillMode = FillMode::Solid;
	CullMode cullMode = CullMode::Back;
};


struct PipelineStateDescription
{
	std::string name;

	struct ShaderData
	{
		const uint8_t* bytecode = nullptr;
		size_t bytecodeSize = 0;
	};

	ShaderData vertexShader;
	ShaderData pixelShader;
	ShaderData geometryShader;

	RasterizerStateDescription rasterizerStateDescription;

	std::vector<VertexElementDesc> inputLayoutElements;
	Topology topology = Topology::TriangleList;

	BlendMode blendMode = BlendMode::Opaque;

	DepthStencilState depthStencilState = DepthStencilState::ReadWrite;
};


class PipelineStateObject
{

	friend class RHI;
	friend class GraphicsCommandList;
public:
	PipelineStateObject();
	~PipelineStateObject();
private:
	std::string myName;
	Topology myTopology = Topology::Undefined;

	Microsoft::WRL::ComPtr<struct ID3D11InputLayout> myInputLayout;
	Microsoft::WRL::ComPtr<struct ID3D11VertexShader> myVertexShader;
	Microsoft::WRL::ComPtr<struct ID3D11PixelShader> myPixelShader;
	Microsoft::WRL::ComPtr<struct ID3D11GeometryShader> myGeometryShader;
	Microsoft::WRL::ComPtr<struct ID3D11BlendState> myBlendState;
	Microsoft::WRL::ComPtr<struct ID3D11DepthStencilState> myDepthStencilState;
	Microsoft::WRL::ComPtr<struct ID3D11RasterizerState> myRasterizerState;
};