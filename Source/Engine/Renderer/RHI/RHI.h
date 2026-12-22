#pragma once

#include <string>
#include <vector>
#include <wrl/client.h>
#include <CommonUtilities.h>
#include "Objects/Texture.h"
#include <filesystem>

class GraphicsCommandList;
struct SamplerDescription;
class Shader;
class Sampler;
struct PipelineStateDescription;
class PipelineStateObject;
struct Vertex;
class Texture;
class Buffer;
class GBuffer;
struct ID3D11Device;
struct ID3D11DeviceContext;
struct IDXGISwapChain;
struct ID3D11DeviceChild;



struct RHIDescription
{
	void* windowHandle = nullptr;
	bool enableDebug = true;
	//int width = 1280;
	//int height = 720;
	
};

class RHI
{
public:

	bool Init(const RHIDescription& aDesc);

	bool CreateBackBuffer();
	bool CreateRenderTarget(std::string_view aName, CommonUtilities::Vector2u aSize, Texture& outRenderTarget) const;
	bool CreateDepthStencil(std::string_view aName, CommonUtilities::Vector2u aSize, Texture& outDepthStencil, bool aCube = false) const;
	//Texture Description?
	bool CreateTexture(std::string_view aName, unsigned aWidth, unsigned aHeight, unsigned aMipLevels, LayoutFormat aFormat, BindFlags aBindFlags, Texture& outTexture, bool aCube = false) const;
	bool CreateTexture(std::string_view aName, const uint8_t* aDDSByteCode, size_t aByteCodeSize, Texture& outTexture) const;

	bool CreateGBuffer(std::string_view aName, unsigned aWidth, unsigned aHeight, GBuffer& outGBuffer) const;

	bool CreateSampler(const SamplerDescription& aSamplerDesc, Sampler& outSampler) const;

	bool CompileShader(ShaderCompileDescription aType, Shader& outShader) const;

	bool CreatePipelineStateObject(const PipelineStateDescription& aDesc, PipelineStateObject& outPSO) const;

	bool CreateDynamicVertexBuffer(std::string_view aName, size_t aSize, size_t aStride, Buffer& outBuffer) const;
	bool CreateVertexBuffer(std::string_view aName, const std::vector<Vertex>& aVertexList, Buffer& outBuffer) const;
	bool CreateIndexBuffer(std::string_view aName, const std::vector<unsigned>& aIndexList, Buffer& outBuffer) const;
	bool CreateConstantBuffer(std::string_view aName, size_t aBufferSize, Buffer& outBuffer) const;
	bool CreateStructuredBuffer(const StructuredBufferDescription& aDesc, Buffer& outBuffer) const;

	bool CreateCommandList(std::string_view aName, GraphicsCommandList& outCommandList) const;
	void ExecuteCommandList(const GraphicsCommandList& aCommandList) const;

	void Present() const;

	void InitImGuiDX11(void* aContext) const;

	void SetRenderTarget(const Texture* aRenderTarget, const Texture* aDepthStencil = nullptr) const;


	const Texture* GetBackBuffer() const { return &myBackBuffer; }
	CommonUtilities::Vector2u GetClientSize() const;

	void PrintInfo();

private:
	void SetObjectName(const Microsoft::WRL::ComPtr<ID3D11DeviceChild>& aObject, std::string_view aName) const;

	Microsoft::WRL::ComPtr<ID3D11Device> myDevice;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> myContext;
	Microsoft::WRL::ComPtr<IDXGISwapChain> mySwapChain;

	HWND myWindowHandle = 0;
//	CommonUtilities::Vector2u myRenderSize;
	Texture myBackBuffer; //this will always be "the same", render target is then created and stays at a specific size... we then "blit" or copy last to back buffer
};

