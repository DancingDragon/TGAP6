#pragma once
#include <wrl/client.h>
#include "RHIStructs.h"
#include <string>

#include "Vector4.hpp"

class Sampler;
class Buffer;
class Texture;
class PipelineStateObject;

class GraphicsCommandList
{

	friend class RHI;
public:
	GraphicsCommandList();
	~GraphicsCommandList();

	GraphicsCommandList(const GraphicsCommandList&) = delete;
	GraphicsCommandList& operator=(const GraphicsCommandList&) = delete;

	GraphicsCommandList(GraphicsCommandList&& aOther) noexcept;
	GraphicsCommandList& operator=(GraphicsCommandList&& aOther) noexcept;

	void FinishCommandList();
	void ResetCommandList();

	bool IsReadyForExecution() const;
	void ClearRenderTarget(const Texture& aRenderTarget, const CommonUtilities::Vector4f& aColor = CommonUtilities::Vector4f::zero) const;
	//void ClearRenderTarget(const Texture& aRenderTarget) const;
	void ClearDepthStencil(const Texture& aDepthStencil) const;
	void SetRenderTarget(const Texture* aRenderTarget, const Texture* aDepthStencil = nullptr) const;
	void SetRenderTargets(const size_t aCount, const Texture* aRenderTargets, const Texture* aDepthStencil = nullptr) const;

	void SetVertexBuffer(const Buffer* aBuffer) const;
	void SetIndexBuffer(const Buffer* aBuffer) const;
	bool UpdateBuffer(const Buffer& aBuffer, const void* aData, size_t aDataSize) const;
	bool UpdateConstantBuffer(const Buffer& aBuffer, const void* aData, size_t aDataSize) const;
	void SetConstantBuffer(const Buffer* aBuffer, unsigned aSlot, PipelineStageFlags aStages) const;
	void SetStructuredBuffer(const Buffer* aBuffer, unsigned aSlot, PipelineStageFlags aStages) const;

	void SetPipelineStateObject(const PipelineStateObject& aPSO) const;
	void SetViewport(const Viewport& aViewport) const;

	void SetPipelineStateObjectOverride(const PipelineStateObject* aOverridePSO, PipelineStageFlags aOverrideStages) const;
	void ClearPipelineStateObjectOverride() const;


	void SetShaderResource(const Texture* aResource, unsigned aSlot, PipelineStageFlags aStages) const;
	void SetShaderResources(const Texture* const* aResourceList, size_t aNumResources, unsigned aStartSlot, PipelineStageFlags aStages) const;

	void SetSampler(const Sampler* aSampler, unsigned aSlot, PipelineStageFlags aStages) const;
	void SetSamplers(const Sampler* const* aSamplerList, size_t aNumSamplers, unsigned aStartSlot, PipelineStageFlags aStages) const;

	void Draw(unsigned aVertexCount) const;
	void DrawIndexed(unsigned aIndexCount, unsigned aIndexOffset) const;
	void DrawIndexedInstanced(unsigned aIndexCount, unsigned aInstanceCount, unsigned aIndexOffset) const;

	void SetMarker(std::string_view aMarker) const;
	void BeginEvent(std::string_view aMarker) const;
	void EndEvent() const;

private:
	std::string myName;

	Microsoft::WRL::ComPtr<struct ID3D11DeviceContext> myContext;
	Microsoft::WRL::ComPtr<struct ID3D11CommandList> myCommandList;
	Microsoft::WRL::ComPtr<struct ID3DUserDefinedAnnotation> myUDA;

	mutable const PipelineStateObject* myOverridePSO = nullptr;
	mutable PipelineStageFlags myOverrideStages = PipelineStage_None;

};