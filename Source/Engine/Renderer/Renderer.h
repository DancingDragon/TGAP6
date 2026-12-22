#pragma once
#include <functional>
#include <unordered_map>

#include "Materials/Material.h"

#include <array>

#include "RHI/GBuffer.h"
#include "RHI/PipelineStateObject.h"
#include "RHI/RHI.h"
#include "RHI/Objects/Buffer.h"
#include "RHI/Objects/Sampler.h"
#include "RHI/Objects/Vertex.h"

#include <CommonUtilities/Quaternion.h>
#include <CommonUtilities/Vector.hpp>

#include "UI/TextWidget.h"
#include "UI/UILoader.h"
#include <mutex>
#include <Scene/GridCell.h>

class Camera;
class Scene;
class Mesh;
struct ShaderReflectionInfo;
struct Geometry;

struct RendererDebugDrawSettings
{
	bool drawBounds = false;
	bool drawLights = false;
	bool freezeCamera = false;
	uint32_t renderMode = 0;

	bool doCulling = true;
	bool doHUD = true;
	bool doSSAO = true;
	bool doBloom = true;
	bool doTonemap = true;
	bool doAmbientLight = true;
	bool doDirectionalLight = true;
	bool doAutoInstancing = true;

};



//using SelectPipelineFunc = std::function<const PipelineStateObject* (const MaterialInterface*)>;

class Renderer
{
	struct RenderContext
	{
		bool drawOpaque = true;
		bool materialChanged = true;
		MaterialInterface const* currentMaterial = nullptr;
		PipelineStateObject const* currentPipeline = nullptr;
		Geometry const* currentGeometry = nullptr;
		const Mesh* currentMesh = nullptr;
	};

public:
	RendererDebugDrawSettings DebugDrawSettings;
	

	Renderer();
	~Renderer();

	bool Init(void* aWindowHandle, int aWidth, int aHeight);

	//Reset command lists before this, will resize frame buffer if needed
	void Begin();
	void Render(GraphicsCommandList& inoutCommandList, const Camera& aCamera, Scene& aScene);// const;
	void DrawRenderTargetToBackBuffer(const GraphicsCommandList& inoutCommandList, const Texture& aRenderTarget) const;
	bool PrepareMeshForRendering(const Mesh& aMesh) const;
	void Present() const;

	//Sprite
	void AddSpriteInstance(const SpriteInstanceData& aSprite);
	void ClearSprites();
	void RemoveSpriteInstance(const std::string& aName);
	void SetSpriteVisibility(const std::string& aName, bool aIsVisible);
	bool GetSpriteVisibility(const std::string& aName);
	void SetAllSpritesVisible(bool aIsVisible);
	void SetSpriteInstance(const SpriteInstanceData& aSprite) {mySpriteInstance = aSprite;}
	bool PrepareUIForRendering(const SpriteInstanceData& anSpriteInstanceData) const;

	bool CreateMaterial(const MaterialDescription& aDescription, Material& outMaterial) const;

	bool LoadTextureFromFile(const std::filesystem::path& aPath, Texture& outTexture) const;

	void SetRenderSize(CommonUtilities::Vector2u);
	CommonUtilities::Vector2u GetRenderSize() const;

	void DrawLine(const CommonUtilities::Vector3f& aFrom, const CommonUtilities::Vector3f& aTo, const CommonUtilities::Vector4f aColor = CommonUtilities::Vector4f::one);

	void DrawCone(float aAngle, float aRange, const CommonUtilities::Vector4f aColor = CommonUtilities::Vector4f::one); //add position?
	void DrawSphere(const CommonUtilities::Vector3f& aPosition, float aRadius, const CommonUtilities::Vector4f aColor = CommonUtilities::Vector4f::one);
	void DrawBox(const CommonUtilities::Vector3f& aExtents, const CommonUtilities::Vector3f& aPosition, const CommonUtilities::Quaternion& aRotation, const CommonUtilities::Vector4f aColor = CommonUtilities::Vector4f::one);
	void DrawAABB(const CommonUtilities::Vector3f& aMin, const CommonUtilities::Vector3f& aMax, const CommonUtilities::Vector4f aColor = CommonUtilities::Vector4f::one);
	void DrawTexture(GraphicsCommandList& anList, std::vector<Texture>& someTextures);

	void PushMatrix(const CommonUtilities::Matrix4f& aMatrix);
	void PopMatrix();

	//this is not related to renderer? could be anywere
	std::pair<CommonUtilities::Matrix4f, CommonUtilities::Matrix4f> ComputeLightBoundingFrustum(const CommonUtilities::Matrix4f& aViewInverse, const CommonUtilities::Vector3f& aLightDir, const float aNearPercent, const float aFarPercent, const float aZmult = 10.0f);

	void SetStreched(bool aStreched) { myCopyStreched = aStreched; }
	bool IsStreched() const { return myCopyStreched; }
	CommonUtilities::Vector2f GetScreenToNDC(CommonUtilities::Vector2f) const;

	RHI& GetRHI() { return myRHI; }

	void ExecuteCommandList(const GraphicsCommandList& aCommandList) const;


	bool CreateAFont(const std::filesystem::path& aFontPath, const std::filesystem::path& aFontAtlas, Font& outFont);
	void SetTextWidget(std::shared_ptr<TextWidget> aTextWidget) { myTextWidget = aTextWidget; }

	bool CreatePipelines();
	const std::filesystem::path& GetShaderRoot() const;

private:
	bool CreateTextureTargets();

	void RenderObject(GraphicsCommandList& inoutCommandList, RenderContext& inoutContext, const DrawData& aDrawData) const;

	void RenderDrawObjects(GraphicsCommandList& inoutCommandList, const std::vector<DrawData>& aDrawObjects);
	void RenderInstanced(GraphicsCommandList& inoutCommandList, RenderContext& inoutContext, size_t aDrawObjectsCount, const DrawData* aDrawObjects);

	void CreateMaterialTextureSlots(const ShaderReflectionInfo& aReflectionInfo, Material& inoutMaterial) const;

	struct ShaderPaths
	{
		std::filesystem::path ForwardRendering;
		std::filesystem::path DeferredRendering;
	};

	RHI myRHI;
	Texture myHDRRenderTarget; //temp?
	Texture myDepthStencil; //also temp?
	Texture myBrdfLUT; 
	Buffer myFrameBuffer;
	Buffer myObjectBuffer;
	Buffer myBoneBuffer;
	Buffer myMaterialBuffer;
	Buffer myLightBuffer;
	Buffer myInstanceBuffer;

	std::vector<CommonUtilities::Matrix4f> myLineTransforms;

	Buffer myLineBuffer;
	PipelineStateObject myLinePipeline;

	std::vector<Sampler> mySamplers;

	std::vector<SimpleVertex> myLines;

	CommonUtilities::Vector2f myRenderSize;
	std::filesystem::path myShaderRoot;
	std::filesystem::path shaderUtilPath;
	std::filesystem::path LightingPath;
	std::filesystem::path UIPath;
	std::filesystem::path PostProcessingPath;

	std::unordered_map<MaterialDomain, std::filesystem::path> myMaterialDomainShaders;
	std::unordered_map<ShadingModel, ShaderPaths> myMaterialShadingModelShaders;

	//lots of thing to copy 
	Buffer myCopyBuffer;
	PipelineStateObject myCopyPipeline;
	PipelineStateObject myTonemapCopyPipeline;

	CommonUtilities::Matrix4f* myInstanceData = nullptr;

	Sampler myCopySampler;
	bool myCopyStreched = true; //enum Streched/Fit(blackbars)?

	//bloom
	std::array<Texture, 6> myBloomTextures;
	unsigned myNumBloomSamples = 5;
	PipelineStateObject myBloomDownsamplePipeline;
	PipelineStateObject myBloomUpsamplePipeline;
	PipelineStateObject myBloomApplyPipeline;

	//debug
	PipelineStateObject myDebugPipeline;


	//
	PipelineStateObject myShadowPipeline;
	PipelineStateObject myDeferredAmbientLightPipeline;
	PipelineStateObject myDeferredDirLightPipeline;
	PipelineStateObject myDeferredPointLightPipeline;
	PipelineStateObject myDeferredSpotLightPipeline;

	//AO
	PipelineStateObject myAOPipeline;
	Texture myAOTexture; //later one half size;

	std::shared_ptr<TextWidget> myTextWidget;

	//Sprite
	PipelineStateObject mySpritePipeline;
	SpriteInstanceData mySpriteInstance;
	std::vector<SpriteInstanceData> mySpriteInstances;

	Material myDefaultMaterial;

	GBuffer myGBuffer;

	std::mutex mySpriteMutex;


};

