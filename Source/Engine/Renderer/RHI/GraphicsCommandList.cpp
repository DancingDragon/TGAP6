#include <Engine.pch.h>
#include "GraphicsCommandList.h"
#include <format>
#include <cassert>
#include <CommonUtilities/StringHelpers.h>
#include <CommonUtilities/Logger.h>
#include "Objects/Texture.h"
#include "Objects/Buffer.h"
#include "Objects/Sampler.h"
#include "PipelineStateObject.h"

using namespace CommonUtilities;

GraphicsCommandList::GraphicsCommandList() = default;
GraphicsCommandList::~GraphicsCommandList() = default;

GraphicsCommandList::GraphicsCommandList(GraphicsCommandList&& aOther) noexcept
{
	*this = std::move(aOther);
}

GraphicsCommandList& GraphicsCommandList::operator=(GraphicsCommandList&& aOther) noexcept
{
	if (this != &aOther)
	{
		myContext.Reset();
		myCommandList.Reset();
		myUDA.Reset();

		aOther.myContext.Swap(myContext);
		aOther.myCommandList.Swap(myCommandList);
		aOther.myUDA.Swap(myUDA);
	}
	return *this;
}

void GraphicsCommandList::FinishCommandList()
{
	assert(!IsReadyForExecution());
	myContext->FinishCommandList(false, &myCommandList);
	const std::string name = std::format("{}_CMD", myName);
	myCommandList->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<unsigned>(sizeof(char) * name.length()), name.data());
}

void GraphicsCommandList::ResetCommandList()
{
	myCommandList.Reset();
	ClearPipelineStateObjectOverride();
}

bool GraphicsCommandList::IsReadyForExecution() const
{
	return myCommandList;
}

void GraphicsCommandList::ClearRenderTarget(const Texture& aRenderTarget, const Vector4f& aColor) const
{
	assert(!IsReadyForExecution());
	float clearColor[4] = { aColor.x, aColor.y, aColor.z, aColor.w };
	myContext->ClearRenderTargetView(aRenderTarget.myRenderTargetView.Get(), clearColor);
}

//void GraphicsCommandList::ClearRenderTarget(const Texture& aRenderTarget) const
//{
//	assert(!IsReadyForExecution());
//	float clearColor[4] = { 0.f, 0.f, 0.f, 0.f };
//	myContext->ClearRenderTargetView(aRenderTarget.myRenderTargetView.Get(), clearColor);
//}

void GraphicsCommandList::ClearDepthStencil(const Texture& aDepthStencil) const
{
	assert(!IsReadyForExecution());
	myContext->ClearDepthStencilView(aDepthStencil.myDepthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);
}

void GraphicsCommandList::SetRenderTarget(const Texture* aRenderTarget, const Texture* aDepthStencil) const
{
	assert(!IsReadyForExecution());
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

void GraphicsCommandList::SetRenderTargets(const size_t aCount, const Texture* aRenderTargets, const Texture* aDepthStencil) const
{
	assert(!IsReadyForExecution());


	if (aCount == 0)
	{
		myContext->OMSetRenderTargets(0, nullptr, nullptr);
	}

	ID3D11RenderTargetView* rtv[8]{};
	D3D11_VIEWPORT viewports[8];

	ID3D11DepthStencilView* dsv = nullptr;

	if (aDepthStencil) dsv = aDepthStencil->myDepthStencilView.Get();

	for (int targetIndex = 0; targetIndex < aCount; targetIndex++)
	{
		rtv[targetIndex] = aRenderTargets[targetIndex].myRenderTargetView.Get();
		memcpy_s(&viewports[targetIndex], sizeof(D3D11_VIEWPORT), &aRenderTargets[targetIndex].myViewport, sizeof(Viewport));
	}

	myContext->OMSetRenderTargets(static_cast<UINT>(aCount), rtv, dsv);
	myContext->RSSetViewports(static_cast<UINT>(aCount), viewports);
}

void GraphicsCommandList::SetVertexBuffer(const Buffer* aBuffer) const
{
	assert(!IsReadyForExecution());
	if (aBuffer)
	{
		const UINT stride = aBuffer->myStride;
		const UINT offset = 0;
		myContext->IASetVertexBuffers(0, 1, aBuffer->myBuffer.GetAddressOf(), &stride, &offset);

	}
	else
	{
		myContext->IASetVertexBuffers(0, 1, nullptr, nullptr, nullptr);
	}
}

void GraphicsCommandList::SetPipelineStateObject(const PipelineStateObject& aPSO) const
{
	assert(!IsReadyForExecution());

	const std::string message = std::format("Change Pipeline State - {}", aPSO.myName);
	SetMarker(message);

	if (myOverrideStages & PipelineStage_InputAssembler)
	{
		myContext->IASetPrimitiveTopology(static_cast<D3D11_PRIMITIVE_TOPOLOGY>(myOverridePSO->myTopology));
		myContext->IASetInputLayout(myOverridePSO->myInputLayout.Get());
	}
	else
	{
		myContext->IASetPrimitiveTopology(static_cast<D3D11_PRIMITIVE_TOPOLOGY>(aPSO.myTopology));
		myContext->IASetInputLayout(aPSO.myInputLayout.Get());
	}
	if (myOverrideStages & PipelineStage_VertexShader)
	{
		myContext->VSSetShader(myOverridePSO->myVertexShader.Get(), nullptr, 0);
	}
	else
	{
		myContext->VSSetShader(aPSO.myVertexShader.Get(), nullptr, 0);
	}

	if (myOverrideStages & PipelineStage_Rasterizer)
	{
		myContext->RSSetState(myOverridePSO->myRasterizerState.Get());
	}
	else
	{
		myContext->RSSetState(aPSO.myRasterizerState.Get());
	}

	if (myOverrideStages & PipelineStage_PixelShader)
	{
		myContext->PSSetShader(myOverridePSO->myPixelShader.Get(), nullptr, 0);
	}
	else
	{
		myContext->PSSetShader(aPSO.myPixelShader.Get(), nullptr, 0);
	}

	if (myOverrideStages & PipelineStage_GeometryShader)
	{
		myContext->GSSetShader(myOverridePSO->myGeometryShader.Get(), nullptr, 0);
	}
	else
	{
		myContext->GSSetShader(aPSO.myGeometryShader.Get(), nullptr, 0);
	}

	if (myOverrideStages & PipelineStage_DepthStencilState)
	{
		myContext->OMSetDepthStencilState(myOverridePSO->myDepthStencilState.Get(), 0);
	}
	else
	{
		myContext->OMSetDepthStencilState(aPSO.myDepthStencilState.Get(), 0);
	}


	float blendStuff[4] = {1,1,1,1};
	UINT mask = 0xffffffff;
	if (myOverrideStages & PipelineStage_BlendState)
	{
		myContext->OMSetBlendState(myOverridePSO->myBlendState.Get(), blendStuff, mask);
	}
	else
	{
		myContext->OMSetBlendState(aPSO.myBlendState.Get(), blendStuff, mask);
	}

}

//void GraphicsCommandList::SetComputePipeline(ComputePipeline& aPipeline) const
//{
//	myContext->CSSetShader(aPipeline.shader.Get(), nullptr, 0);
//}

void GraphicsCommandList::SetViewport(const Viewport& aViewport) const
{
	D3D11_VIEWPORT viewport
	{
		.TopLeftX = aViewport.topLeftX,
		.TopLeftY = aViewport.topLeftY,
		.Width = aViewport.width,
		.Height = aViewport.height,
		.MinDepth = aViewport.minDepth,
		.MaxDepth = aViewport.maxDepth,
	};

	myContext->RSSetViewports(1, &viewport);
}

void GraphicsCommandList::SetPipelineStateObjectOverride(const PipelineStateObject* aOverridePSO, PipelineStageFlags aOverrideStages) const
{
	myOverridePSO = aOverridePSO;
	myOverrideStages = aOverrideStages;
}

void GraphicsCommandList::ClearPipelineStateObjectOverride() const
{
	myOverridePSO = nullptr;
	myOverrideStages = PipelineStage_None;
}

void GraphicsCommandList::SetShaderResource(const Texture* aResource, unsigned aSlot, PipelineStageFlags aStages) const
{

	ID3D11ShaderResourceView* srv = nullptr;
	if (aResource)
	{
		srv = aResource->myShaderResourceView.Get();
	}

	if (aStages & PipelineStage_VertexShader)
	{
		myContext->VSSetShaderResources(aSlot, 1, &srv);
	}
	if (aStages & PipelineStage_PixelShader)
	{
		myContext->PSSetShaderResources(aSlot, 1, &srv);
	}
	if (aStages & PipelineStage_GeometryShader)
	{
		myContext->GSSetShaderResources(aSlot, 1, &srv);
	}
}

void GraphicsCommandList::SetShaderResources(const Texture* const* aResourceList, size_t aNumResources, unsigned aStartSlot, PipelineStageFlags aStages) const
{

	std::vector<ID3D11ShaderResourceView*> srvs(aNumResources);
	for (size_t i = 0; i < aNumResources; i++)
	{
		const Texture* currentTexture = aResourceList[i];
		if (currentTexture)
		{
			srvs[i] = currentTexture->myShaderResourceView.Get();
		}
	}

	if (aStages & PipelineStage_VertexShader)
	{
		myContext->VSSetShaderResources(aStartSlot, static_cast<UINT>(srvs.size()), srvs.data());
	}
	if (aStages & PipelineStage_PixelShader)
	{
		myContext->PSSetShaderResources(aStartSlot, static_cast<UINT>(srvs.size()), srvs.data());
	}
}


void GraphicsCommandList::SetSampler(const Sampler* aSampler, unsigned aSlot, PipelineStageFlags aStages) const
{

	ID3D11SamplerState* sampler = nullptr;
	if (aSampler)
	{
		sampler = aSampler->mySampler.Get();
	}

	if (aStages & PipelineStage_VertexShader)
	{
		myContext->VSSetSamplers(aSlot, 1, &sampler);
	}
	if (aStages & PipelineStage_PixelShader)
	{
		myContext->PSSetSamplers(aSlot, 1, &sampler);
	}
}

void GraphicsCommandList::SetSamplers(const Sampler* const* aSamplerList, size_t aNumSamplers, unsigned aStartSlot, PipelineStageFlags aStages) const
{

	std::vector<ID3D11SamplerState*> samplers(aNumSamplers);
	for (size_t i = 0; i < aNumSamplers; i++)
	{
		const Sampler* currentSampler = aSamplerList[i];
		if (currentSampler)
		{
			samplers[i] = currentSampler->mySampler.Get();
		}
	}

	if (aStages & PipelineStage_VertexShader)
	{
		myContext->VSSetSamplers(aStartSlot, static_cast<UINT>(samplers.size()), samplers.data());
	}
	if (aStages & PipelineStage_PixelShader)
	{
		myContext->PSSetSamplers(aStartSlot, static_cast<UINT>(samplers.size()), samplers.data());
	}
	if (aStages & PipelineStage_GeometryShader)
	{
		myContext->GSSetSamplers(aStartSlot, static_cast<UINT>(samplers.size()), samplers.data());
	}
}

void GraphicsCommandList::SetIndexBuffer(const Buffer* aBuffer) const
{
	assert(!IsReadyForExecution());
	if (aBuffer)
	{
		myContext->IASetIndexBuffer(aBuffer->myBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
	}
	else
	{
		myContext->IASetIndexBuffer(nullptr, DXGI_FORMAT_UNKNOWN, 0);
	}
}




bool GraphicsCommandList::UpdateBuffer(const Buffer& aBuffer, const void* aData, size_t aDataSize) const
{
	assert(!IsReadyForExecution());
	if (!aBuffer.IsValid())
	{
		LOG("GraphicsCommandList - Trying to update invalid buffer! Buffer name: {}", aBuffer.myName);
		return false;
	}

	if (aBuffer.mySize < aDataSize)
	{
		LOG("GraphicsCommandList - Trying to update buffer with data larger than buffer size! Buffer name: {}, Buffer size: {}, Data size: {}", aBuffer.myName, aBuffer.mySize, aDataSize);
		return false;
	}

	D3D11_MAPPED_SUBRESOURCE mappedResource{};

	const HRESULT result = myContext->Map(aBuffer.myBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result))
	{
		LOG("GraphicsCommandList - Failed to map constant buffer! Buffer name: {}, Error code: {}", aBuffer.myName, result);
		return false;
	}

	memcpy_s(mappedResource.pData, aBuffer.mySize, aData, aDataSize);

	myContext->Unmap(aBuffer.myBuffer.Get(), 0);

	return true;
}

bool GraphicsCommandList::UpdateConstantBuffer(const Buffer& aBuffer, const void* aData, size_t aDataSize) const
{
	assert(!IsReadyForExecution());
	if (!aBuffer.IsValid() || aBuffer.myType != BufferType::ConstantBuffer)
	{
		LOG( "GraphicsCommandList - Trying to update invalid constant buffer! Buffer name: {}", aBuffer.myName);
		return false;
	}

	if (aBuffer.mySize < aDataSize)
	{
		LOG( "GraphicsCommandList - Trying to update constant buffer with data larger than buffer size! Buffer name: {}, Buffer size: {}, Data size: {}", aBuffer.myName, aBuffer.mySize, aDataSize);
		return false;
	}

	D3D11_MAPPED_SUBRESOURCE mappedResource{};

	const HRESULT result = myContext->Map(aBuffer.myBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result))
	{
		LOG("GraphicsCommandList - Failed to map constant buffer! Buffer name: {}, Error code: {}", aBuffer.myName, result);
		return false;
	}

	memcpy_s(mappedResource.pData, aBuffer.mySize, aData, aDataSize);

	myContext->Unmap(aBuffer.myBuffer.Get(), 0);

	return true;
}
void GraphicsCommandList::SetConstantBuffer(const Buffer* aBuffer, unsigned aSlot, PipelineStageFlags aFlags) const
{
	assert(!IsReadyForExecution());
	ID3D11Buffer* bufferPtr = aBuffer ? aBuffer->myBuffer.Get() : nullptr;

	if (aFlags & PipelineStage_VertexShader)
	{
		myContext->VSSetConstantBuffers(aSlot, 1, &bufferPtr);
	}
	if (aFlags & PipelineStage_PixelShader)
	{
		myContext->PSSetConstantBuffers(aSlot, 1, &bufferPtr);
	}
	if (aFlags & PipelineStage_GeometryShader)
	{
		myContext->GSSetConstantBuffers(aSlot, 1, &bufferPtr);
	}
}

void GraphicsCommandList::SetStructuredBuffer(const Buffer* aBuffer, unsigned aSlot, PipelineStageFlags aStages) const
{
	assert(!IsReadyForExecution());

	if (aStages & PipelineStage_ComputeShader)
	{
		auto* uav = aBuffer ? aBuffer->myUav.Get() : nullptr;
		myContext->CSSetUnorderedAccessViews(aSlot, 1, &uav, nullptr);
	}

	if (aStages & PipelineStage_VertexShader)
	{
		auto* srv = aBuffer ? aBuffer->mySrv.Get() : nullptr;
		myContext->VSSetShaderResources(aSlot, 1, &srv);
	}

	if (aStages & PipelineStage_PixelShader)
	{
		auto* srv = aBuffer ? aBuffer->mySrv.Get() : nullptr;
		myContext->PSSetShaderResources(aSlot, 1, &srv);
	}
}


void GraphicsCommandList::Draw(unsigned aVertexCount) const
{
	assert(!IsReadyForExecution());
	myContext->Draw(aVertexCount, 0);
}

void GraphicsCommandList::DrawIndexed(unsigned aIndexCount, unsigned aIndexOffset) const
{
	assert(!IsReadyForExecution());
	myContext->DrawIndexed(aIndexCount, aIndexOffset, 0);
}


void GraphicsCommandList::DrawIndexedInstanced(unsigned aIndexCount, unsigned aInstanceCount, unsigned aIndexOffset) const
{
	assert(!IsReadyForExecution());
	myContext->DrawIndexedInstanced(aIndexCount, aInstanceCount, aIndexOffset, 0, 0);
}

void GraphicsCommandList::SetMarker(std::string_view aMarker) const
{
	assert(!IsReadyForExecution());
	const std::wstring wideMarker = str::StringToWide(aMarker.data());
	myUDA->SetMarker(wideMarker.c_str());
}

void GraphicsCommandList::BeginEvent(std::string_view aMarker) const
{
	assert(!IsReadyForExecution());
	const std::wstring wideEvent = str::StringToWide(aMarker.data());
	myUDA->BeginEvent(wideEvent.c_str());
}

void GraphicsCommandList::EndEvent() const
{
	assert(!IsReadyForExecution());
	myUDA->EndEvent();
}