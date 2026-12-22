#include <Engine.pch.h>
#include "RHI.h"

#include <cassert>
#include <d3dcompiler.h>
#include <fstream>
#include <CommonUtilities/Logger.h>
#include <ThirdParty/DDSLoader/DDSTextureLoader11.h>

#include "DX11IncludeHandler.h"
#include "GBuffer.h"
#include "GraphicsCommandList.h"
#include "PipelineStateObject.h"
#include "RHIStructs.h"
#include "Objects/Buffer.h"
#include "Objects/Sampler.h"
#include "Objects/Shader.h"
#include "Objects/Texture.h"
#include "Objects/Vertex.h"

using namespace Microsoft::WRL;
using namespace CommonUtilities;

static DXGI_FORMAT TranslateToFormat(LayoutFormat aType)
{
	//use an array?
	switch (aType)
	{
	case LayoutFormat::R32G32B32A32_typeless:
		return DXGI_FORMAT_R32G32B32A32_TYPELESS;
	case LayoutFormat::R32G32B32A32_float:
		return DXGI_FORMAT_R32G32B32A32_FLOAT;
	case LayoutFormat::R32G32B32A32_uint:
		return DXGI_FORMAT_R32G32B32A32_UINT;
	case LayoutFormat::R32G32B32A32_sint:
	case LayoutFormat::R16G16B16A16_typeless:
		return DXGI_FORMAT_R16G16B16A16_TYPELESS;
	case LayoutFormat::R16G16B16A16_float:
		return DXGI_FORMAT_R16G16B16A16_FLOAT;
	case LayoutFormat::R16G16B16A16_uint:
		return DXGI_FORMAT_R16G16B16A16_UINT;
	case LayoutFormat::R16G16B16A16_sint:
		return DXGI_FORMAT_R32G32B32A32_SINT;
	case LayoutFormat::R32G32B32_typeless:
		return DXGI_FORMAT_R32G32B32_TYPELESS;
	case LayoutFormat::R32G32B32_float:
		return DXGI_FORMAT_R32G32B32_FLOAT;
	case LayoutFormat::R32G32B32_uint:
		return DXGI_FORMAT_R32G32B32_UINT;
	case LayoutFormat::R32G32B32_sint:
		return DXGI_FORMAT_R32G32B32_SINT;
	case LayoutFormat::R32G32_typeless:
		return DXGI_FORMAT_R32G32_TYPELESS;
	case LayoutFormat::R32G32_float:
		return DXGI_FORMAT_R32G32_FLOAT;
	case LayoutFormat::R32G32_uint:
		return DXGI_FORMAT_R32G32_UINT;
	case LayoutFormat::R32G32_sint:
		return DXGI_FORMAT_R32G32_SINT;
	case LayoutFormat::R32_typeless:
		return DXGI_FORMAT_R32_TYPELESS;
	case LayoutFormat::R32_float:
		return DXGI_FORMAT_R32_FLOAT;
	case LayoutFormat::R32_uint:
		return DXGI_FORMAT_R32_UINT;
	case LayoutFormat::R32_sint:
		return DXGI_FORMAT_R32_SINT;
	case LayoutFormat::D32_float:
		return DXGI_FORMAT_D32_FLOAT;
	case LayoutFormat::R16G16_float:
		return DXGI_FORMAT_R16G16_FLOAT;
	case LayoutFormat::R16G16_uint:
		return DXGI_FORMAT_R16G16_UINT;
	default:
		break;
	}
	LOG_ERROR("TYPE FORMAT MISSING");
	assert(false);
	return DXGI_FORMAT_UNKNOWN;
}



bool RHI::Init(const RHIDescription& aDesc)
{
	myWindowHandle = static_cast<HWND>(aDesc.windowHandle);
	bool enableDebug = aDesc.enableDebug;
	HRESULT result = E_FAIL;
	ComPtr<IDXGIFactory> dxFactory;
	result = CreateDXGIFactory(__uuidof(IDXGIFactory), &dxFactory);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create DXGI Factory! Error code: 0x{:X}", result);
		return false;
	}

	LOG("Initializing RHI...");

	ComPtr<IDXGIAdapter> tempAdapter;
	std::vector<ComPtr<IDXGIAdapter>> adapters;
	while (dxFactory->EnumAdapters(static_cast<UINT>(adapters.size()), &tempAdapter) != DXGI_ERROR_NOT_FOUND)
	{
		adapters.emplace_back(tempAdapter);
	}

	ComPtr<IDXGIAdapter> selectedAdapter;
	DXGI_ADAPTER_DESC selectedAdapterDesc{};
	for (const auto& adapter : adapters)
	{
		DXGI_ADAPTER_DESC adapterDesc{};
		adapter->GetDesc(&adapterDesc);
		if (adapterDesc.DedicatedVideoMemory > selectedAdapterDesc.DedicatedVideoMemory)
		{
			selectedAdapter = adapter;
			selectedAdapterDesc = adapterDesc;
		}
	}

	const wchar_t* wSelectedName = selectedAdapterDesc.Description;
	const std::string addapterName = str::WideToString(wSelectedName);

	LOG("Selected adapter: {} with {} MB of dedicated video memory", addapterName, selectedAdapterDesc.DedicatedVideoMemory / (1024 * 1024));

	result = D3D11CreateDevice(
		selectedAdapter.Get(),
		D3D_DRIVER_TYPE_UNKNOWN,
		NULL,
		enableDebug ? D3D11_CREATE_DEVICE_DEBUG : 0,
		NULL, 0,
		D3D11_SDK_VERSION,
		&myDevice,
		NULL,
		&myContext
	);

	if (FAILED(result))
	{
		LOG_ERROR("Failed to create D3D11 Device! Error code: {}", result);
		return false;
	}


	ComPtr<ID3D11Debug> deviceDebug;
	myDevice.As(&deviceDebug);
	if (deviceDebug)
	{
		ComPtr<ID3D11InfoQueue> infoQueue;
		deviceDebug->QueryInterface(IID_PPV_ARGS(&infoQueue));

		D3D11_MESSAGE_ID mask[] =
		{
			D3D11_MESSAGE_ID_SETPRIVATEDATA_CHANGINGPARAMS
		};
		D3D11_INFO_QUEUE_FILTER filter{};
		filter.DenyList.NumIDs = _countof(mask);
		filter.DenyList.pIDList = mask;
		infoQueue->AddStorageFilterEntries(&filter);

	}

	const std::string deviceName = "Device";
	myDevice->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(deviceName.length() * sizeof(char)), deviceName.data());

	const std::string contextName = "Context";
	myContext->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(contextName.length() * sizeof(char)), contextName.data());

	DXGI_SWAP_CHAIN_DESC swapChainDesc{};

	swapChainDesc.OutputWindow = myWindowHandle;
	swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.BufferCount = 2;
	swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.Windowed = true;


	result = dxFactory->CreateSwapChain(myDevice.Get(), &swapChainDesc, &mySwapChain);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create Swap Chain! Error code: {}", result);
		return false;
	}

	const std::string swapChainName = "SwapChain";
	mySwapChain->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(swapChainName.length() * sizeof(char)), swapChainName.data());


	CreateBackBuffer();

	LOG("RHI initialized successfully!");

	return true;
}

bool RHI::CreateBackBuffer() 
{
	HRESULT result{};
	const Vector2u clientSize = GetClientSize();
	if (myBackBuffer.myRenderTargetView)
	{
		myContext->ClearState();
		//myContext->Flush(); //not needed??
		//myBackBuffer.myRenderTargetView->Release(); //this is poop dont use
		myBackBuffer.myRenderTargetView.Reset(); //use reset not release annars kan man inte återanvända skiten..
		result = mySwapChain->ResizeBuffers(2, 0, 0, DXGI_FORMAT_UNKNOWN, DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING);
		if (FAILED(result))
		{
			LOG_ERROR("Failed resize swap chain buffers (command list not reset?)! Error code: {}", result);
			return false;
		}
	}

	ComPtr<ID3D11Texture2D> backBufferTexture;
	result = mySwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), &backBufferTexture);

	if (FAILED(result))
	{
		LOG_ERROR("Failed to get back buffer texture! Error code: {}", result);
		return false;
	}
	
	SetObjectName(backBufferTexture, "BackBuffer_T2D");

	result = myDevice->CreateRenderTargetView(backBufferTexture.Get(), nullptr, &myBackBuffer.myRenderTargetView);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create Render Target View! Error code: {}", result);
		return false;
	}

	SetObjectName(myBackBuffer.myRenderTargetView, "BackBuffer_RTV");

	Viewport viewport{ 0,0, static_cast<float>(clientSize.x), static_cast<float>(clientSize.y), 0, 1 };
	myBackBuffer.myViewport = viewport;

	return true;
}

bool RHI::CreateRenderTarget(std::string_view aName, Vector2u aSize, Texture& outRenderTarget) const
{
	D3D11_TEXTURE2D_DESC textureDesc{};
	textureDesc.Width = aSize.x;
	textureDesc.Height = aSize.y;
	textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	textureDesc.Usage = D3D11_USAGE_DEFAULT;
	textureDesc.CPUAccessFlags = 0;
	textureDesc.MipLevels = 1;
	textureDesc.ArraySize = 1;
	textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE; //controll with some flags?
	textureDesc.SampleDesc.Count = 1;
	textureDesc.SampleDesc.Quality = 0;
	textureDesc.MiscFlags = 0;

	ComPtr<ID3D11Texture2D> renderTexture;
	HRESULT result = myDevice->CreateTexture2D(&textureDesc, nullptr, &renderTexture);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create render target texture! Error code: {}", result);
		return false;
	}
	const std::string textureName = std::format("{}_RT_T2D", aName);
	SetObjectName(renderTexture, textureName);

	result = myDevice->CreateRenderTargetView(renderTexture.Get(), nullptr, &outRenderTarget.myRenderTargetView);

	if (FAILED(result))
	{
		LOG_ERROR("CreateRenderTexture failed. Error code:  {}", result);
		return false;
	}
	const std::string rtvName = std::format("{}_RT_RTV", aName);
	SetObjectName(outRenderTarget.myRenderTargetView, rtvName);


	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = textureDesc.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = textureDesc.MipLevels;
	srvDesc.Texture2D.MostDetailedMip = 0;
	result = myDevice->CreateShaderResourceView(renderTexture.Get(), &srvDesc, &outRenderTarget.myShaderResourceView);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create render target SRV! Error code: {}", result);
		return false;
	}
	const std::string srvName = std::format("{}_RT_SRV", aName);
	SetObjectName(outRenderTarget.myShaderResourceView, srvName);



	Viewport viewport{ 0,0, static_cast<float>(aSize.x), static_cast<float>(aSize.y), 0, 1 };
	outRenderTarget.myViewport = viewport;
	return true;
}

bool RHI::CreateDepthStencil(std::string_view aName, Vector2u aSize, Texture& outDepthStencil, bool aCube) const
{
	D3D11_TEXTURE2D_DESC depthStencilDesc{};
	depthStencilDesc.Width = aSize.x;
	depthStencilDesc.Height = aSize.y;
	depthStencilDesc.Format = DXGI_FORMAT_R32_TYPELESS;
	depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
	depthStencilDesc.CPUAccessFlags = 0;
	depthStencilDesc.MipLevels = 1;
	depthStencilDesc.ArraySize = aCube ? 6 : 1;
	depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
	depthStencilDesc.SampleDesc.Count = 1;
	depthStencilDesc.SampleDesc.Quality = 0;
	depthStencilDesc.MiscFlags = aCube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;

	ComPtr<ID3D11Texture2D> depthStencilTexture;
	HRESULT result = myDevice->CreateTexture2D(&depthStencilDesc, nullptr, &depthStencilTexture);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create depth stencil texture! Error code: {}", result);
		return false;
	}
	const std::string textureName = std::format("{}_DepthStencil_T2D",aName);
	SetObjectName(depthStencilTexture, textureName);

	D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
	dsvDesc.ViewDimension = aCube ? D3D11_DSV_DIMENSION_TEXTURE2DARRAY : D3D11_DSV_DIMENSION_TEXTURE2D;
	dsvDesc.Texture2DArray.ArraySize = depthStencilDesc.ArraySize;

	result = myDevice->CreateDepthStencilView(depthStencilTexture.Get(), &dsvDesc, &outDepthStencil.myDepthStencilView);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create depth stencil view! Error code: {}", result);
		return false;
	}
	const std::string dsvName = std::format("{}_DepthStencil_DSV", aName);
	SetObjectName(outDepthStencil.myDepthStencilView, dsvName);


	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_R32_FLOAT;
	srvDesc.ViewDimension = aCube ? D3D11_SRV_DIMENSION_TEXTURECUBE : D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = depthStencilDesc.MipLevels;
	srvDesc.Texture2D.MostDetailedMip = 0;
	//srvDesc.Texture2DArray.ArraySize = depthStencilDesc.ArraySize;
	result = myDevice->CreateShaderResourceView(depthStencilTexture.Get(), &srvDesc, &outDepthStencil.myShaderResourceView);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create depth SRV! Error code: {}", result);
		return false;
	}
	const std::string srvName = std::format("{}_SRV", aName);
	SetObjectName(outDepthStencil.myShaderResourceView, srvName);

	Viewport viewport
	{
		0,0, static_cast<float>(depthStencilDesc.Width), static_cast<float>(depthStencilDesc.Height), 0, 1
	};
	outDepthStencil.myViewport = viewport;
	return true;
}

bool RHI::CreateTexture(std::string_view aName, unsigned aWidth, unsigned aHeight, unsigned aMipLevels, LayoutFormat aFormat, BindFlags aBindFlags, Texture& outTexture, bool aCube) const
{
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = aWidth;
	desc.Height = aHeight;
	desc.Format = TranslateToFormat(aFormat);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.CPUAccessFlags = 0;
	desc.MipLevels = aMipLevels;
	desc.ArraySize = aCube ? 6 : 1;
	desc.BindFlags = static_cast<unsigned>(aBindFlags);
	desc.SampleDesc.Count = 1;
	desc.SampleDesc.Quality = 0;
	desc.MiscFlags = aCube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;
	
	ComPtr<ID3D11Texture2D> texture;
	HRESULT result = myDevice->CreateTexture2D(&desc, nullptr, &texture);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create depth stencil texture! Error code: {}", result);
		return false;
	}
	const std::string textureName = std::format("{}_T2D", aName);
	SetObjectName(texture, textureName);


	if ((aBindFlags & BindFlags::RenderTarget) != BindFlags::None) {
		result = myDevice->CreateRenderTargetView(texture.Get(), nullptr, &outTexture.myRenderTargetView);

		if (FAILED(result))
		{
			LOG_ERROR("CreateRenderTexture failed. Error code:  {}", result);
			return false;
		}
		const std::string rtvName = std::format("{}_RTV", aName);
		SetObjectName(outTexture.myRenderTargetView, rtvName);
	}

	if ((aBindFlags & BindFlags::ShaderResource) != BindFlags::None) {
		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
		srvDesc.Format = desc.Format;
		srvDesc.ViewDimension = aCube ? D3D11_SRV_DIMENSION_TEXTURECUBE : D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = desc.MipLevels;
		srvDesc.Texture2D.MostDetailedMip = 0;
		srvDesc.Texture2DArray.ArraySize = desc.ArraySize;
		result = myDevice->CreateShaderResourceView(texture.Get(), &srvDesc, &outTexture.myShaderResourceView);
		if (FAILED(result))
		{
			LOG_ERROR("Failed to create render target SRV! Error code: {}", result);
			return false;
		}
		const std::string srvName = std::format("{}_SRV", aName);
		SetObjectName(outTexture.myShaderResourceView, srvName);
	}

	if ((aBindFlags & BindFlags::DepthStencil) != BindFlags::None) {
		D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
		dsvDesc.Format = desc.Format;
		dsvDesc.ViewDimension = aCube ? D3D11_DSV_DIMENSION_TEXTURE2DARRAY : D3D11_DSV_DIMENSION_TEXTURE2D;
		dsvDesc.Texture2DArray.ArraySize = desc.ArraySize;

		result = myDevice->CreateDepthStencilView(texture.Get(), &dsvDesc, &outTexture.myDepthStencilView);
		if (FAILED(result))
		{
			LOG_ERROR("Failed to create depth stencil view! Error code: {}", result);
			return false;
		}
		const std::string dsvName = std::format("{}_DSV", aName);
		SetObjectName(outTexture.myDepthStencilView, dsvName);
	}

	Viewport viewport
	{
		0,0, static_cast<float>(desc.Width), static_cast<float>(desc.Height), 0, 1
	};
	outTexture.myViewport = viewport;
	return true;
}

bool RHI::CreateTexture(std::string_view aName, const uint8_t* aByteCode, size_t aByteCodeSize, Texture& outTexture) const
{
	assert(!aName.empty());
	ComPtr<ID3D11Resource> resource;
	ComPtr<ID3D11ShaderResourceView> srv;
	const HRESULT result = DirectX::CreateDDSTextureFromMemory(myDevice.Get(), aByteCode, aByteCodeSize, &resource, &srv);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to load texture {}", aName);
		return false;
	}


	SetObjectName(resource, aName);
	const std::string srvName = std::format("{}_SRV", aName);
	SetObjectName(srv, srvName);
	outTexture.myShaderResourceView = srv;
	outTexture.myName = aName;
	return true;
}

bool RHI::CreateSampler(const SamplerDescription& aDesc, Sampler& outSampler) const
{
	assert(!aDesc.name.empty());

	D3D11_SAMPLER_DESC samplerDesc = CD3D11_SAMPLER_DESC(D3D11_DEFAULT);
	samplerDesc.Filter = static_cast<D3D11_FILTER>(aDesc.filterMode);
	samplerDesc.AddressU = static_cast<D3D11_TEXTURE_ADDRESS_MODE>(aDesc.addressMode);
	samplerDesc.AddressV = static_cast<D3D11_TEXTURE_ADDRESS_MODE>(aDesc.addressMode);
	samplerDesc.AddressW = static_cast<D3D11_TEXTURE_ADDRESS_MODE>(aDesc.addressMode);
	samplerDesc.ComparisonFunc = static_cast<D3D11_COMPARISON_FUNC>(aDesc.compareFunc);
	samplerDesc.BorderColor[0] = aDesc.borderColor.x;
	samplerDesc.BorderColor[1] = aDesc.borderColor.y;
	samplerDesc.BorderColor[2] = aDesc.borderColor.z;
	samplerDesc.BorderColor[3] = aDesc.borderColor.w;

	const HRESULT result = myDevice->CreateSamplerState(&samplerDesc, &outSampler.mySampler);
	if (FAILED(result))
	{
		LOG_ERROR("RHI - Failed to Sampler {}! Error code: {}", aDesc.name, result);
	
		return false;
	}

	SetObjectName(outSampler.mySampler, std::format("{}_PS", aDesc.name));

	outSampler.myDescription = aDesc;
	return true;
}

bool RHI::CreatePipelineStateObject(const PipelineStateDescription& aDesc, PipelineStateObject& outPSO) const
{
	assert(!aDesc.name.empty());

	bool hasError = false;

	if (aDesc.vertexShader.bytecode)
	{
		ComPtr<ID3D11VertexShader> vertexShader;
		const HRESULT result = myDevice->CreateVertexShader(aDesc.vertexShader.bytecode, aDesc.vertexShader.bytecodeSize, nullptr, &vertexShader);
		if (FAILED(result))
		{
			LOG_ERROR("RHI - Failed to create vertex shader for PSO {}! Error code: {}", aDesc.name, result);
			hasError = true;
		}
		else
		{
			const std::string vertexShaderName = std::format("{}_VS", aDesc.name);
			SetObjectName(vertexShader, vertexShaderName);
			outPSO.myVertexShader = vertexShader;
		}
	}

	if (aDesc.pixelShader.bytecode)
	{
		ComPtr<ID3D11PixelShader> pixelShader;
		const HRESULT result = myDevice->CreatePixelShader(
			aDesc.pixelShader.bytecode,
			aDesc.pixelShader.bytecodeSize,
			nullptr,
			&pixelShader);
		if (FAILED(result))
		{
			LOG_ERROR("RHI - Failed to create pixel shader for PSO {}! Error code: {}", aDesc.name, result);
			hasError = true;
		}
		else
		{
			const std::string pixelShaderName = std::format("{}_PS", aDesc.name);
			SetObjectName(pixelShader, pixelShaderName);
			outPSO.myPixelShader = pixelShader;
		}
	}

	if (aDesc.geometryShader.bytecode)
	{
		ComPtr<ID3D11GeometryShader> shader;
		const HRESULT result = myDevice->CreateGeometryShader(
			aDesc.geometryShader.bytecode,
			aDesc.geometryShader.bytecodeSize,
			nullptr,
			&shader);
		if (FAILED(result))
		{
			LOG_ERROR("RHI - Failed to create geomerty shader for PSO {}! Error code: {}", aDesc.name, result);
			hasError = true;
		}
		else
		{
			const std::string pixelShaderName = std::format("{}_GS", aDesc.name);
			SetObjectName(shader, pixelShaderName);
			outPSO.myGeometryShader = shader;
		}
	}

	if (!aDesc.inputLayoutElements.empty())
	{

		std::vector<D3D11_INPUT_ELEMENT_DESC> inputElementDescs;
		inputElementDescs.reserve(aDesc.inputLayoutElements.size());

		for (const auto& element : aDesc.inputLayoutElements)
		{
			D3D11_INPUT_ELEMENT_DESC desc{};
			desc.SemanticName = element.semanticName.c_str();
			desc.SemanticIndex = element.semanticIndex;
			desc.Format = static_cast<DXGI_FORMAT>(element.format);
			desc.InputSlot = 0;
			desc.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
			desc.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
			inputElementDescs.push_back(desc);
		}

		ComPtr<ID3D11InputLayout> inputLayout;

		const HRESULT result = myDevice->CreateInputLayout(
			inputElementDescs.data(),
			static_cast<UINT>(inputElementDescs.size()),
			aDesc.vertexShader.bytecode,
			aDesc.vertexShader.bytecodeSize,
			&inputLayout);

		if (FAILED(result))
		{
			LOG_ERROR("RHI - Failed to create input layout for PSO {}! Error code: {}", aDesc.name, result);
			hasError = true;
		}
		else
		{
			const std::string inputLayoutName = std::format("{}_IL", aDesc.name);
			SetObjectName(inputLayout, inputLayoutName);
			outPSO.myInputLayout = inputLayout;
		}
	}
	else
	{
		//this might be on purpose
		//LOG("RHI - No data to create input layout for {}", aDesc.name);
	}


	{
		D3D11_RASTERIZER_DESC rasterizerStateDesc{};
		rasterizerStateDesc.CullMode = aDesc.rasterizerStateDescription.cullMode == CullMode::Back ? D3D11_CULL_BACK : aDesc.rasterizerStateDescription.cullMode == CullMode::Front ? D3D11_CULL_FRONT : D3D11_CULL_NONE;
		rasterizerStateDesc.FillMode = aDesc.rasterizerStateDescription.fillMode == FillMode::Solid ? D3D11_FILL_SOLID : D3D11_FILL_WIREFRAME;
		//rastDesc
		ComPtr<ID3D11RasterizerState> rasterizerState;
		const HRESULT result = myDevice->CreateRasterizerState(&rasterizerStateDesc, &rasterizerState);
		if (FAILED(result))
		{
			LOG_ERROR("RHI - Failed to create rasterizer state for PSO {}! Error code: {}", aDesc.name, result);
			hasError = true;
		}
		else
		{
			const std::string rasterizerStateName = std::format("{}_RS", aDesc.name);
			SetObjectName(rasterizerState, rasterizerStateName);
			outPSO.myRasterizerState = rasterizerState;
		}
	}

	//blend mode
	{

		switch (aDesc.blendMode)
		{	
		case BlendMode::Opaque:
		{
			outPSO.myBlendState = nullptr;
		}
			break;
		case BlendMode::Alpha:
		{
			D3D11_RENDER_TARGET_BLEND_DESC blend{};

			blend.BlendEnable = true;
			blend.SrcBlend = D3D11_BLEND_SRC_ALPHA;
			blend.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
			blend.BlendOp = D3D11_BLEND_OP_ADD;
			blend.SrcBlendAlpha = D3D11_BLEND_ONE;
			blend.DestBlendAlpha = D3D11_BLEND_ZERO;
			blend.BlendOpAlpha = D3D11_BLEND_OP_ADD;
			blend.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

			D3D11_BLEND_DESC desc = CD3D11_BLEND_DESC(D3D11_DEFAULT);
		
			desc.RenderTarget[0] = blend;

			ComPtr<ID3D11BlendState> blendState;
			const HRESULT result = myDevice->CreateBlendState(&desc, &blendState);
			if (FAILED(result))
			{
				LOG_ERROR("RHI - Failed to create blend state for PSO {}! Error code: {}", aDesc.name, result);
				hasError = true;
			}
			else 
			{
				outPSO.myBlendState = blendState;
			}

			break;
		}
		case BlendMode::Additive:
		{
			D3D11_RENDER_TARGET_BLEND_DESC blend{};

			blend.BlendEnable = true;
			blend.SrcBlend = D3D11_BLEND_ONE;
			blend.DestBlend = D3D11_BLEND_ONE;
			blend.BlendOp = D3D11_BLEND_OP_ADD;
			blend.SrcBlendAlpha = D3D11_BLEND_ONE;
			blend.DestBlendAlpha = D3D11_BLEND_ONE;
			blend.BlendOpAlpha = D3D11_BLEND_OP_ADD;
			blend.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;


			D3D11_BLEND_DESC desc = CD3D11_BLEND_DESC(D3D11_DEFAULT);

			desc.RenderTarget[0] = blend;

			ComPtr<ID3D11BlendState> blendState;
			const HRESULT result = myDevice->CreateBlendState(&desc, &blendState);
			if (FAILED(result))
			{
				LOG_ERROR("RHI - Failed to create blend state for PSO {}! Error code: {}", aDesc.name, result);
				hasError = true;
			}
			else
			{
				outPSO.myBlendState = blendState;
			}

			break;
		}
		default:
			break;
		}
	}

	//Depth stencil state
	{
		D3D11_DEPTH_STENCIL_DESC desc = CD3D11_DEPTH_STENCIL_DESC(D3D11_DEFAULT);
		switch (aDesc.depthStencilState)
		{
		case DepthStencilState::ReadWrite: // Use default settings.
			break;
		case DepthStencilState::ReadOnly: // Only Read existing Depth, dont write new.
			desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
			break;
		case DepthStencilState::Disabled: // Dont use Depth at all. Treat as Depth = nullptr .
			desc.DepthEnable = false;
			desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
			desc.DepthFunc = D3D11_COMPARISON_ALWAYS;
			break;
		}
		ComPtr<ID3D11DepthStencilState> depthState;
		const HRESULT result = myDevice->CreateDepthStencilState(&desc, &depthState);
		if (FAILED(result))
		{
			LOG("RHI - Failed to create depth stencil state for PSO {}! Error code: {}", aDesc.name, result);
			hasError = true;
		}
		else
		{
			outPSO.myDepthStencilState = depthState;
		}
	}

	outPSO.myName = aDesc.name;
	outPSO.myTopology = aDesc.topology;

	return !hasError;
}

bool RHI::CreateDynamicVertexBuffer(std::string_view aName, size_t aByteSize, size_t aStride, Buffer& outBuffer) const
{
	if (aByteSize == 0 || aStride == 0)
	{
		LOG_ERROR("Trying to create vertex buffer with empty! Buffer name: {}", aName);
		return false;
	}

	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	bufferDesc.ByteWidth = static_cast<UINT>(aByteSize);

	const HRESULT result = myDevice->CreateBuffer(&bufferDesc, nullptr, &outBuffer.myBuffer);

	if (FAILED(result))
	{
		LOG_ERROR("Failed to create vertex buffer! Buffer name: {}, Error code: {}", aName, result);
		return false;
	}

	std::string bufferName = std::format("{}_VB", aName);
	SetObjectName(outBuffer.myBuffer, bufferName);

	outBuffer.myName = aName;
	outBuffer.mySize = bufferDesc.ByteWidth;
	outBuffer.myStride = static_cast<UINT>(aStride);
	outBuffer.myType = BufferType::VertexBuffer;

	return true;
}

bool RHI::CreateVertexBuffer(std::string_view aName, const std::vector<Vertex>& aVertexList, Buffer& outBuffer) const
{
	if (aVertexList.empty())
	{
		LOG_ERROR("Trying to create vertex buffer with empty vertex list! Buffer name: {}", aName);
		return false;
	}

	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
	bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bufferDesc.CPUAccessFlags = 0;
	bufferDesc.ByteWidth = static_cast<UINT>(sizeof(Vertex) * aVertexList.size());

	D3D11_SUBRESOURCE_DATA data{};
	data.pSysMem = aVertexList.data();

	const HRESULT result = myDevice->CreateBuffer(&bufferDesc, &data, &outBuffer.myBuffer);

	if (FAILED(result))
	{
		LOG_ERROR("Failed to create vertex buffer! Buffer name: {}, Error code: {}", aName, result);
		return false;
	}

	std::string bufferName = std::format("{}_VB", aName);
	SetObjectName(outBuffer.myBuffer, bufferName);

	outBuffer.myName = aName;
	outBuffer.mySize = bufferDesc.ByteWidth;
	outBuffer.myStride = sizeof(Vertex);
	outBuffer.myType = BufferType::VertexBuffer;

	return true;
}

bool RHI::CreateIndexBuffer(std::string_view aName, const std::vector<unsigned>& aIndexList, Buffer& outBuffer) const
{
	if (aIndexList.empty())
	{
		LOG_ERROR("Trying to create index buffer with empty index list! Buffer name: {}", aName);
		return false;
	}

	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
	bufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	bufferDesc.CPUAccessFlags = 0;
	bufferDesc.ByteWidth = static_cast<UINT>(sizeof(unsigned) * aIndexList.size());

	D3D11_SUBRESOURCE_DATA data{};
	data.pSysMem = aIndexList.data();

	const HRESULT result = myDevice->CreateBuffer(&bufferDesc, &data, &outBuffer.myBuffer);

	if (FAILED(result))
	{
		LOG_ERROR("Failed to create index buffer! Buffer name: {}, Error code: {}", aName, result);
		return false;
	}

	std::string bufferName = std::format("{}_IB", aName);
	SetObjectName(outBuffer.myBuffer, bufferName);

	outBuffer.myName = aName;
	outBuffer.mySize = bufferDesc.ByteWidth;
	outBuffer.myStride = sizeof(unsigned);
	outBuffer.myType = BufferType::IndexBuffer;

	return true;
}

bool RHI::CreateConstantBuffer(std::string_view aName, size_t aBufferSize, Buffer& outBuffer) const
{
	if (aBufferSize > 65536)
	{
		LOG_ERROR("Trying to create constant buffer larger than 64KB! Buffer name: {}, Buffer size: {}", aName, aBufferSize);
		return false;
	}

	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	bufferDesc.ByteWidth = static_cast<UINT>(aBufferSize);

	const HRESULT result = myDevice->CreateBuffer(&bufferDesc, nullptr, &outBuffer.myBuffer);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create constant buffer! Buffer name: {}, Error code: {}", aName, result);
		return false;
	}

	SetObjectName(outBuffer.myBuffer, std::format("{}_CB", aName));

	outBuffer.myName = aName;
	outBuffer.mySize = aBufferSize;
	outBuffer.myStride = static_cast<unsigned>(aBufferSize);
	outBuffer.myType = BufferType::ConstantBuffer;

	return true;
}


bool RHI::CreateStructuredBuffer(const StructuredBufferDescription& aDesc, Buffer& outBuffer) const
{
	size_t totalSize = aDesc.elementStride * aDesc.elementCount;

	if (totalSize % 16 != 0)
	{
		LOG("Structured buffer size has to be a multiple of 16! Buffer name: {}, Buffer size: {}", aDesc.name, totalSize);
		return false;
	}

	outBuffer.myName = aDesc.name;
	outBuffer.mySize = totalSize;
	outBuffer.myStride = static_cast<unsigned>(totalSize);
	outBuffer.myType = BufferType::StructuredBuffer;

	// Create buffer

	D3D11_BUFFER_DESC bufferDesc = {};
	bufferDesc.Usage = aDesc.cpuAccessible ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT;
	bufferDesc.BindFlags = aDesc.cpuAccessible ? D3D11_BIND_SHADER_RESOURCE : D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
	bufferDesc.ByteWidth = (UINT)totalSize;
	bufferDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	bufferDesc.StructureByteStride = (UINT)aDesc.elementStride;
	bufferDesc.CPUAccessFlags = aDesc.cpuAccessible ? D3D11_CPU_ACCESS_WRITE : 0;

	D3D11_SUBRESOURCE_DATA initialData = {};
	if (aDesc.initialData == nullptr)
	{
		initialData.pSysMem = new char[totalSize];
		memset((void*)initialData.pSysMem, 0, totalSize);
	}
	else
	{
		initialData.pSysMem = aDesc.initialData;
	}

	HRESULT result = myDevice->CreateBuffer(&bufferDesc, &initialData, &outBuffer.myBuffer);
	if (FAILED(result))
	{
		LOG("Failed to create structured buffer! Buffer name: {}, Error code: {}", aDesc.name, result);
		return false;
	}

	if (aDesc.initialData == nullptr) delete initialData.pSysMem;

	SetObjectName(outBuffer.myBuffer, std::format("{}_SB", aDesc.name));

	// Create UAV
	if (!aDesc.cpuAccessible)
	{
		D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
		uavDesc.Buffer.FirstElement = 0;
		uavDesc.Buffer.NumElements = (UINT)aDesc.elementCount;
		uavDesc.Format = DXGI_FORMAT_UNKNOWN;
		uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;

		result = myDevice->CreateUnorderedAccessView(outBuffer.myBuffer.Get(), &uavDesc, &outBuffer.myUav);
		if (FAILED(result))
		{
			LOG("Failed to create UAV for structured buffer! Buffer name: {}, Error code: {}", aDesc.name, result);
			return false;
		}
	}

	// Create SRV

	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = (UINT)aDesc.elementCount;
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;

	result = myDevice->CreateShaderResourceView(outBuffer.myBuffer.Get(), &srvDesc, &outBuffer.mySrv);
	if (FAILED(result))
	{
		LOG("Failed to create SRV for structured buffer! Buffer name: {}, Error code: {}", aDesc.name, result);
		return false;
	}

	return true;
}

bool RHI::CreateCommandList(std::string_view aName, GraphicsCommandList& outCommandList) const
{
	assert(!outCommandList.myContext);
	const HRESULT result = myDevice->CreateDeferredContext(0, &outCommandList.myContext);
	if (FAILED(result))
	{
		LOG_ERROR("Failed to create command list!");
		return false;

	}

	const std::string name = std::format("{}_CTX", aName);
	SetObjectName(outCommandList.myContext, name);

	outCommandList.myName = aName;
	outCommandList.myContext->QueryInterface(IID_PPV_ARGS(&outCommandList.myUDA));

	return true;
}

void RHI::ExecuteCommandList(const GraphicsCommandList& aCommandList) const
{
	assert(aCommandList.IsReadyForExecution());
	myContext->ExecuteCommandList(aCommandList.myCommandList.Get(), false);
}


void RHI::Present() const
{
	mySwapChain->Present(0, DXGI_PRESENT_ALLOW_TEARING);
}

void RHI::InitImGuiDX11(void* aContext) const
{
	auto func = static_cast<void(*)(ID3D11Device*, ID3D11DeviceContext*)>(aContext);
	func(myDevice.Get(), myContext.Get());
}

void RHI::SetRenderTarget(const Texture* aRenderTarget, const Texture* aDepthStencil) const
{
	ID3D11RenderTargetView* rtv = nullptr;
	ID3D11DepthStencilView* dsv = nullptr;
	D3D11_VIEWPORT viewport = { 0,0,0,0,0,1 };
	if (aRenderTarget)
	{
		rtv = aRenderTarget->myRenderTargetView.Get();
		memcpy_s(&viewport, sizeof(D3D11_VIEWPORT), &aRenderTarget->myViewport, sizeof(Viewport));
	}

	if (aDepthStencil)
	{
		dsv = aDepthStencil->myDepthStencilView.Get();
		if (!aRenderTarget)
		{
			memcpy_s(&viewport, sizeof(D3D11_VIEWPORT), &aDepthStencil->myViewport, sizeof(Viewport));
		}
	}

	myContext->OMSetRenderTargets(1, &rtv, dsv);
	myContext->RSSetViewports(1, &viewport);
}

void RHI::SetObjectName(const Microsoft::WRL::ComPtr<ID3D11DeviceChild>& aObject, std::string_view aName) const
{
	if (aObject)
	{
		aObject->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(aName.length()), aName.data());
	}
}

Vector2u RHI::GetClientSize() const
{
	RECT clientRect{};
	GetClientRect(myWindowHandle, &clientRect);
	const unsigned width = static_cast<unsigned>(clientRect.right - clientRect.left);
	const unsigned height = static_cast<unsigned>(clientRect.bottom - clientRect.top);

	return { width, height };
}

void RHI::PrintInfo()
{
	DXGI_SWAP_CHAIN_DESC desc;
	mySwapChain->GetDesc(&desc);
	LOG("back buffer: width = {}, height = {}", desc.BufferDesc.Width, desc.BufferDesc.Height);

}

bool RHI::CompileShader(ShaderCompileDescription aDescription,  Shader& outShader) const
{
	std::ifstream codeFile(aDescription.filePath, std::ios::binary);
	std::ostringstream codeFileStream;
	codeFileStream << codeFile.rdbuf();
	codeFile.close();

	const std::string shaderSource = codeFileStream.str();

	if (shaderSource.empty())
	{
		LOG("RHI::CompileShader - No source provided at {}", aDescription.filePath.generic_string());
		return false;
	}
	std::string shaderTarget(6, ' ');
	switch (aDescription.type)
	{
	case ShaderType::Vertex:
		shaderTarget = "vs_5_0";
		break;
	case ShaderType::Pixel:
		shaderTarget = "ps_5_0";
		break;
	case ShaderType::Compute:
		shaderTarget = "cs_5_0";
		break;
	case ShaderType::Geometry:
		shaderTarget = "gs_5_0";
		break;
	default:
		LOG("Unknown ShaderType");
		return false;
	}

	std::vector<D3D_SHADER_MACRO> macros;
	unsigned compileFlags = 0;
	compileFlags |= D3DCOMPILE_WARNINGS_ARE_ERRORS;
	if (aDescription.compileDebug)
	{
		compileFlags |= D3DCOMPILE_DEBUG;
		macros.emplace_back(D3D_SHADER_MACRO{ .Name = "_DEBUG", .Definition = "1" });
	}
	macros.emplace_back(D3D_SHADER_MACRO{ .Name = "_DX11", .Definition = "1" });
	macros.emplace_back(D3D_SHADER_MACRO{ .Name = nullptr, .Definition = nullptr });

	ComPtr<ID3DBlob> compiledShader = nullptr;
	ComPtr<ID3DBlob> errorMessages = nullptr;

	ID3DInclude* includeHandler = D3D_COMPILE_STANDARD_FILE_INCLUDE;
	
	DX11IncludeHandler handler(aDescription.shaderRoot, aDescription.filePath, aDescription.onIncludeCallback);

	includeHandler = &handler;

	const HRESULT result = D3DCompile(
		shaderSource.data(),
		shaderSource.size(),
		aDescription.filePath.string().c_str(),
		macros.data(),
		includeHandler,
		aDescription.entry.c_str(),
		shaderTarget.c_str(),
		compileFlags,
		0,
		&compiledShader,
		&errorMessages
	);

	if (FAILED(result))
	{
		Logger::Log(LogVerbosity::Error, "\nShader compilation failed");
		if (errorMessages)
		{
			const std::string message = static_cast<const char*>(errorMessages->GetBufferPointer());
			Logger::Log(LogVerbosity::Error,"{}", message);
 		}
		return false;
	}

	outShader.myBlob = compiledShader;
	outShader.myType = aDescription.type;

	return true;
}


bool RHI::CreateGBuffer(std::string_view aName, unsigned aWidth, unsigned aHeight, GBuffer& outGBuffer) const
{
	assert(!aName.empty());

	// To make texture creation easier and keep a debug name available.
	struct GBufferTextureInfo
	{
		std::string Name;
		DXGI_FORMAT Format;
	};

	// This order matters! Make SURE you always keep the GBuffer order
	// the same in all places. I.e. both here and in the shader code!
	// If there's a mismatch you will get very strange behavior.
	std::vector<GBufferTextureInfo> textureInfos = {
		{ "Albedo", DXGI_FORMAT_R8G8B8A8_UNORM },
		{ "Normal", DXGI_FORMAT_R16G16B16A16_SNORM },
		{ "Surface", DXGI_FORMAT_R8G8B8A8_UNORM },
		{ "Emission", DXGI_FORMAT_R16G16B16A16_FLOAT },
		{ "WorldPosition", DXGI_FORMAT_R32G32B32A32_FLOAT }
	};

	// Base texture description.
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = aWidth;
	desc.Height = aHeight;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	// desc.Format - This will be set in the loop below.
	desc.SampleDesc.Count = 1;
	desc.SampleDesc.Quality = 0;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
	desc.CPUAccessFlags = 0;
	desc.MiscFlags = 0;

	outGBuffer.myName = aName;

	for (size_t t = 0; t < textureInfos.size(); ++t)
	{
		const GBufferTextureInfo& info = textureInfos[t];
		desc.Format = info.Format;

		ComPtr<ID3D11Texture2D> texture;
		HRESULT result = myDevice->CreateTexture2D(&desc, nullptr, &texture);
		if (FAILED(result))
		{
			LOG("Failed to create the GBuffer {} channel {}!", aName, info.Name);
			return false;
		}
		const std::string textureName = std::format("{}_{}_T2D", aName, info.Name);
		SetObjectName(texture, textureName);

		ComPtr<ID3D11RenderTargetView> rtv;
		result = myDevice->CreateRenderTargetView(texture.Get(), nullptr, &rtv);
		if (FAILED(result))
		{
			LOG("Failed to create the GBuffer {} channel {}!", aName, info.Name);
			return false;
		}

		const std::string rtvName = std::format("{}_{}_RTV", aName, info.Name);
		SetObjectName(rtv, rtvName);

		ComPtr<ID3D11ShaderResourceView> srv;
		result = myDevice->CreateShaderResourceView(texture.Get(), nullptr, &srv);
		if (FAILED(result))
		{
			LOG("Failed to create the GBuffer {} channel {}!", aName, info.Name);
			return false;
		}

		const std::string srvName = std::format("{}_{}_SRV", aName, info.Name);
		SetObjectName(srv, srvName);

		outGBuffer.myTextures[t].myRenderTargetView = rtv;
		outGBuffer.myTextures[t].myShaderResourceView = srv;
		outGBuffer.myTextures[t].myName = info.Name;
		outGBuffer.myTextures[t].myViewport.topLeftX = 0;
		outGBuffer.myTextures[t].myViewport.topLeftY = 0;
		outGBuffer.myTextures[t].myViewport.width = static_cast<float>(aWidth);
		outGBuffer.myTextures[t].myViewport.height = static_cast<float>(aHeight);
		outGBuffer.myTextures[t].myViewport.minDepth = 0;
		outGBuffer.myTextures[t].myViewport.maxDepth = 1;
	}

	return true;
}