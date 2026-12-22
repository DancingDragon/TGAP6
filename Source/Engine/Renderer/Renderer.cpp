#include <Engine.pch.h>

#include "Renderer.h"

#include <Engine.h>
#include <fstream>
#include <GameTime.h>
#include <Input.h>
#include <Logger.h>
#include <FileWatcher/FileWatcher.h>

#include <INTERNAL_Brdf_LUT_PS.h>
#include <INTERNAL_Copy_PS.h>
#include <INTERNAL_Copy_VS.h>
#include <INTERNAL_CubeShadow_GS.h>
#include <INTERNAL_Lines_PS.h>
#include <INTERNAL_Lines_VS.h>
#include <INTERNAL_Quad_VS.h>

#include <ResourceSystem/AssetLibrary.h>

#include <Scene/Entity.h>
#include <Scene/Scene.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Scene/EngineComponents/Light.h>

#include "Materials/Material.h"

#include "RHI/GraphicsCommandList.h"
#include "RHI/PipelineStateObject.h"
#include "RHI/ShaderReflectionInfo.h"
#include "RHI/Objects/Camera.h"
#include "RHI/Objects/ConstantBuffers.h"
#include "RHI/Objects/Mesh.h"
#include "RHI/Objects/Shader.h"

#include "Scene/GridCell.h"
#include "Scene/EngineComponents/Light.h"
#include <WindowsWindow.h>

#include <Renderer/Particles/ParticleSystem.h>

#include "ThirdParty/ImGui/imgui.h"

//#include <PerfProf.h>

//#define RETURN_FALSE_IF_FALSE(cond) \
//{ \
//	if (!(cond)) { \
//		assert((cond)); \
//		return false; \
//    } \
//} 

#define RETURN_FALSE_IF_FALSE(cond) \
{ \
	if (!(cond)) { \
		return false; \
    } \
} 


using namespace CommonUtilities;

constexpr unsigned DepthSlot = 25;

void FillLightData(LightBuffer& inoutBuffer, unsigned aPosition, const Light& aLight)
{
	LightData& data = inoutBuffer.lights[aPosition];
	LightBuffer& lightBuffer = inoutBuffer;
	const Light& light = aLight;
	data.type = static_cast<unsigned>(light.type);
	switch (aLight.type)
	{
	case LightType::Directional:
	{
		Vector4f uv[4]
		{
			{0,0,.5f,.5f},{.5f,0,.5f,.5f},{0,.5f,.5f,.5f},{.5f,.5f,.5f,.5f}
		};

		float ranges[]{ .950f,.990f,.998f, 1.0f }; //later allow this to be set
		unsigned numCascades = light.numCascades;
		if (numCascades <= 1) {
			numCascades = 1;
			uv[0] = { 0, 0, 1, 1 }; //use the whole
			ranges[0] = 1; //maybe dont override this if we want shorder shadows 
		}
		else if (numCascades > 4)
		{
			numCascades = 4;
			LOG("CSM greater than 4 not allowed, doing 4...");
		}

		lightBuffer.numCascades = numCascades;
		memcpy_s(lightBuffer.ranges, sizeof(float) * 4, ranges, sizeof(float) * 4);
		memcpy_s(lightBuffer.uvs, sizeof(Vector4f) * 4, uv, sizeof(Vector4f) * 4);

		data.position = light.position;
		data.direction = light.direction;
		data.color = light.color;
		data.intensity = light.intensity;
		data.innerCone = 0.0f;
		data.outerCone = 0.0f;
		data.range = 0.0f;

		for (unsigned i = 0; i < numCascades; i++)
		{
			//??
		}


		break;
	}
	case LightType::Point:
	{
		data.direction = Vector3f::forward;
		data.position = light.position;
		data.color = light.color;
		data.intensity = light.intensity;
		data.innerCone = 0;
		data.outerCone = 0;
		data.range = light.range;
		data.viewProjectionTexture = Matrix4f::Identity;
		break;
	}

	case LightType::Spot:
	{
		data.direction = light.direction;
		data.position = light.position;
		data.color = light.color;
		data.intensity = light.intensity;
		data.innerCone = light.innerCone / 2.f;
		data.outerCone = light.outerCone / 2.f;
		data.range = light.range;
		//	data.viewProjectionTexture = ;
		break;
	}
	default:
		break;
	}
}


constexpr size_t MAX_LINE_VERTS = 1000;
constexpr size_t MAX_INSTANCED = 1024;


Renderer::Renderer()
= default;

Renderer::~Renderer()
= default;

bool Renderer::Init(void* aWindowHandle, int aWidth, int aHeight)
{
	{
		RHIDescription desc;
		desc.enableDebug = true;
		desc.windowHandle = aWindowHandle;
		bool result = myRHI.Init(desc);
		if (!result)
		{
			return false;
		}
	}

	Vector2u renderSize = { static_cast<unsigned>(aWidth), static_cast<unsigned>(aHeight) };
	myRenderSize = renderSize.ToType<float>();

	CreateTextureTargets();

	RETURN_FALSE_IF_FALSE(myRHI.CreateConstantBuffer("FrameBuffer", sizeof(FrameBuffer), myFrameBuffer));
	RETURN_FALSE_IF_FALSE(myRHI.CreateConstantBuffer("ObjectBuffer", sizeof(ObjectBuffer), myObjectBuffer));
	RETURN_FALSE_IF_FALSE(myRHI.CreateConstantBuffer("LightBuffer", sizeof(LightBuffer), myLightBuffer));
	RETURN_FALSE_IF_FALSE(myRHI.CreateConstantBuffer("BoneBuffer", sizeof(Matrix4f) * 128, myBoneBuffer));
	RETURN_FALSE_IF_FALSE(myRHI.CreateConstantBuffer("MaterialBuffer", Material::MATERIAL_BUFFER_SIZE, myMaterialBuffer));

	myInstanceData = new Matrix4f[MAX_INSTANCED];

	StructuredBufferDescription instanceBufferDesc;

	instanceBufferDesc.elementCount = MAX_INSTANCED;
	instanceBufferDesc.elementStride = sizeof(Matrix4f);
	instanceBufferDesc.name = "InstanceBuffer";
	instanceBufferDesc.cpuAccessible = true;

	if (!myRHI.CreateStructuredBuffer(instanceBufferDesc, myInstanceBuffer))
	{
		LOG("Failed to create instance buffer");
	}

	myShaderRoot = "../Source/Engine/Renderer/Shaders";

	if (std::filesystem::exists("./Shaders"))
	{
		myShaderRoot = "./Shaders";
	}
	if (!std::filesystem::exists(myShaderRoot))
	{
		LOG("Shader root missing");
	}

	shaderUtilPath = myShaderRoot / "ShaderUtils";
	LightingPath = myShaderRoot / "Lighting";
	UIPath = myShaderRoot / "UI";
	PostProcessingPath = myShaderRoot / "PostProcessing";



	//std::filesystem::path shaderRoot = "Shaders";

	myMaterialDomainShaders.insert({ MaterialDomain::Surface, shaderUtilPath / "Surface_VS.hlsl" });
	myMaterialDomainShaders.insert({ MaterialDomain::Font, UIPath / "Font_VS.hlsl" });
	myMaterialDomainShaders.insert({ MaterialDomain::ScreenSurface, UIPath / "ScreenSurface_VS.hlsl" });


	ShaderPaths unlitShaderPaths;
	unlitShaderPaths.ForwardRendering = LightingPath / "Unlit_PS.hlsl";
	unlitShaderPaths.DeferredRendering = shaderUtilPath / "Deferred_PS.hlsl";

	ShaderPaths litShaderPaths;
	litShaderPaths.ForwardRendering = LightingPath / "Lit_PS.hlsl";
	litShaderPaths.DeferredRendering = shaderUtilPath / "Deferred_PS.hlsl";

	ShaderPaths UIShaderPaths;
	UIShaderPaths.ForwardRendering = UIPath / "Font_PS.hlsl";
	UIShaderPaths.DeferredRendering = UIPath / "Font_PS.hlsl";

	myMaterialShadingModelShaders.insert({ ShadingModel::Lit,litShaderPaths });
	myMaterialShadingModelShaders.insert({ ShadingModel::Unlit,unlitShaderPaths });
	myMaterialShadingModelShaders.insert({ ShadingModel::UI,UIShaderPaths });


	MaterialDescription defaultMaterialDesc;
	defaultMaterialDesc.name = "Default Material";
	defaultMaterialDesc.domain = MaterialDomain::Surface;
	defaultMaterialDesc.shadingModel = ShadingModel::Lit;
	defaultMaterialDesc.blendMode = BlendMode::Opaque;

	CreateMaterial(defaultMaterialDesc, myDefaultMaterial);

	//samplers (system??)
	{
		SamplerDescription samplerDesc;
		samplerDesc.name = "TrilinearWrap";
		samplerDesc.addressMode = SamplerAddressMode::Wrap;
		samplerDesc.filterMode = SamplerFilterMode::Trilinear;
		//samplerDesc.compareFunc = Sam
		Sampler sampler;
		RETURN_FALSE_IF_FALSE(myRHI.CreateSampler(samplerDesc, sampler));
		mySamplers.emplace_back(std::move(sampler));
	}

	{
		SamplerDescription samplerDesc;
		samplerDesc.name = "ShadowComparison";
		samplerDesc.addressMode = SamplerAddressMode::Border;
		samplerDesc.filterMode = SamplerFilterMode::ComparisonLinearPoint;
		samplerDesc.compareFunc = SamplerCompareFunc::LessEqual;
		samplerDesc.borderColor = { 1,1,1,1 };
		Sampler sampler;
		RETURN_FALSE_IF_FALSE(myRHI.CreateSampler(samplerDesc, sampler));
		mySamplers.emplace_back(std::move(sampler));
	}

	{
		SamplerDescription samplerDesc;
		samplerDesc.name = "LinearClamp";
		samplerDesc.addressMode = SamplerAddressMode::Clamp;
		samplerDesc.filterMode = SamplerFilterMode::Linear;
		Sampler sampler;
		RETURN_FALSE_IF_FALSE(myRHI.CreateSampler(samplerDesc, sampler));
		mySamplers.emplace_back(std::move(sampler));
	}


	//create lut for brdf
	{
		unsigned lutSize = 256;
		RETURN_FALSE_IF_FALSE(myRHI.CreateTexture("BrdfLUT", lutSize, lutSize, 1, LayoutFormat::R16G16_float, BindFlags::ShaderResource | BindFlags::RenderTarget, myBrdfLUT))

			PipelineStateDescription lutPSODesc;
		lutPSODesc.name = "TempLUTBrdf";
		lutPSODesc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
		lutPSODesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
		lutPSODesc.pixelShader.bytecode = INTERNAL_Brdf_LUT_PS_ByteCode;
		lutPSODesc.pixelShader.bytecodeSize = sizeof(INTERNAL_Brdf_LUT_PS_ByteCode);
		lutPSODesc.topology = Topology::TriangleStrip;
		//lutPSODesc.inputLayoutElements = Vertex::GetDescription();
		PipelineStateObject lutPSO;
		RETURN_FALSE_IF_FALSE(myRHI.CreatePipelineStateObject(lutPSODesc, lutPSO))

			GraphicsCommandList cmd;
		myRHI.CreateCommandList("Init", cmd);
		cmd.ResetCommandList();

		//do the things 
		cmd.SetPipelineStateObject(lutPSO);
		cmd.SetRenderTarget(&myBrdfLUT, nullptr);
		cmd.Draw(4);

		cmd.FinishCommandList();
		myRHI.ExecuteCommandList(cmd);
	}


	//copy wopy
	{
		PipelineStateDescription pipelineDesc;

		pipelineDesc.name = "CopyPipeline";
		pipelineDesc.topology = Topology::TriangleList;
		pipelineDesc.vertexShader.bytecode = INTERNAL_Copy_VS_ByteCode;
		pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Copy_VS_ByteCode);
		pipelineDesc.pixelShader.bytecode = INTERNAL_Copy_PS_ByteCode;
		pipelineDesc.pixelShader.bytecodeSize = sizeof(INTERNAL_Copy_PS_ByteCode);

		RETURN_FALSE_IF_FALSE(myRHI.CreatePipelineStateObject(pipelineDesc, myCopyPipeline))

			SamplerDescription samplerDesc;
		samplerDesc.name = "Copy";
		samplerDesc.borderColor = Vector4f::zero;
		samplerDesc.addressMode = SamplerAddressMode::Border;
		samplerDesc.filterMode = SamplerFilterMode::Linear;
		RETURN_FALSE_IF_FALSE(myRHI.CreateSampler(samplerDesc, myCopySampler));

		RETURN_FALSE_IF_FALSE(myRHI.CreateConstantBuffer("Copy", sizeof(Vector4f), myCopyBuffer))
	}




	myLines.reserve(MAX_LINE_VERTS);
	myRHI.CreateDynamicVertexBuffer("Lines", sizeof(SimpleVertex) * MAX_LINE_VERTS, sizeof(SimpleVertex), myLineBuffer);


	RETURN_FALSE_IF_FALSE(CreatePipelines());
	//

	return true;
}



void Renderer::Begin()
{
	Vector2f currentBackBufferSize = { myRHI.GetBackBuffer()->GetViewport().width, myRHI.GetBackBuffer()->GetViewport().height };

	if (myRHI.GetClientSize() != currentBackBufferSize.ToType<unsigned>())
	{
		myRHI.CreateBackBuffer();
	}
}

struct ActiveLight
{
	std::vector<DrawData> inView;
	Matrix4f view;
	Matrix4f proj;
	const Light* light = nullptr;
};

struct ActiveDirectionalLight
{
	std::vector<DrawData> inView[4];
	Matrix4f view[4];
	Matrix4f proj[4];
	const Light* light = nullptr;
};

void Renderer::Render(GraphicsCommandList& inoutCommandList, const Camera& aCamera, Scene& aScene)// const
{
	//SCOPED_PERFPROF;
	inoutCommandList.ClearRenderTarget(myAOTexture);



	std::vector<DrawData> drawThese;
	drawThese.reserve(2000);

	if (ANY_DEBUG)
	{
		if (Input::IsKeyPressed(KeyCode::F6))
		{
			DebugDrawSettings.renderMode = (DebugDrawSettings.renderMode + 1) % static_cast<int>(DebugRenderMode::Count);
		}
		if (Input::IsKeyPressed(KeyCode::F5))
		{
			DebugDrawSettings.renderMode = (DebugDrawSettings.renderMode + static_cast<int>(DebugRenderMode::Count) - 1) % static_cast<int>(DebugRenderMode::Count);
		}
	}

	GridCell cell;

	for (auto geometry : aScene.GetComponents<Geometry>())
	{
		if (geometry && geometry->mesh && geometry->IsActive())
		{
			Vector4f sphere = geometry->GetBoundingSphereWorldSpace();
			if (DebugDrawSettings.doCulling)
			{
				geometry->SetVisible(false);
				cell.Add(sphere, geometry, 0);
			}
			else
			{
				DrawData data;
				data.geometry = geometry;
				data.distance = 0; //do compute?
				drawThese.push_back(data);
			}
		}
	}

	static Camera freezeCamera; //maybe not static..
	Camera camera;

	if (DebugDrawSettings.freezeCamera)
	{
		camera = freezeCamera;
	}
	else
	{
		camera = aCamera;
		freezeCamera = camera;
	}

	Matrix4f viewProj = camera.GetView() * camera.GetProjection();
	Frustum cameraFrustum;
	cameraFrustum.SetFromMatrix(viewProj, true);
	cell.Query(cameraFrustum, drawThese);
	Matrix4f inverseViewProj = viewProj.GetInverse(); //for tha CSM


	if (DebugDrawSettings.freezeCamera)
	{
		PushMatrix(inverseViewProj);
		DrawAABB({ -1, -1,0 }, { 1,1,1 });
		PopMatrix();
	}


	ActiveDirectionalLight activeDirectionalLight;
	std::vector<ActiveLight> activeLights;

	int numLights = 0;
	for (Light* light : aScene.GetComponents<Light>())
	{
		if (!light->isActive) continue;
		switch (light->type)
		{
		case LightType::Directional:
		{

			activeDirectionalLight.light = light;

			float ranges[]{ .950f,.990f,.998f, 1.0f }; //later allow this to be set
			unsigned numCascades = light->numCascades;
			if (numCascades <= 1) {
				numCascades = 1;
				ranges[0] = 1; //maybe dont override this if we want shorder shadows 
			}
			else if (numCascades > 4)
			{
				numCascades = 4;
				LOG("CSM greater than 4 not allowed, doing 4...");
			}

			for (unsigned cascadeIndex = 0; cascadeIndex < numCascades; cascadeIndex++)
			{
				float endRange = ranges[cascadeIndex];
				auto [view, proj] = ComputeLightBoundingFrustum(inverseViewProj, light->direction, 0, endRange, 6);

				Frustum lightFrustum;
				lightFrustum.SetFromMatrix(view * proj);
				activeDirectionalLight.view[cascadeIndex] = view;
				activeDirectionalLight.proj[cascadeIndex] = proj;
				std::atomic_int counter = 0;

				if (DebugDrawSettings.doCulling)
				{
					cell.Query(lightFrustum, activeDirectionalLight.inView[cascadeIndex]);
				}
				else
				{
					activeDirectionalLight.inView[cascadeIndex] = drawThese;
				}
				numLights++;
			}

			numLights++;
		}
		break;
		case LightType::Spot:
		{

			Vector4f sphere = { light->position.x,light->position.y,light->position.z,light->range };
			if (cameraFrustum.Intersect(sphere))
			{
				//you could do a better filtering of spots here...
			}
			else
			{
				continue;
			}

			activeLights.emplace_back();
			activeLights.back().light = light;
			Matrix4f view = Matrix4f::CreateLookAt(light->position, light->position + light->direction);
			Matrix4f proj = Matrix4f::CreatePerspective(light->outerCone, 1.0f, 10.0f, light->range);
			Frustum lightFrustum;
			activeLights.back().view = view;
			activeLights.back().proj = proj;
			lightFrustum.SetFromMatrix(view * proj);

			if (DebugDrawSettings.doCulling)
			{
				cell.Query(lightFrustum, activeLights.back().inView);
			}
			else
			{
				activeLights.back().inView = drawThese;
			}
			numLights++;
		}
		break;
		case LightType::Point:
		{
			Vector4f sphere = { light->position.x,light->position.y,light->position.z,light->range };
			if (!cameraFrustum.Intersect(sphere))
			{
				continue;
			}

			activeLights.emplace_back();
			activeLights.back().light = light;
			Matrix4f view = Matrix4f::CreateTranslation(-light->position);
			Matrix4f proj = Matrix4f::CreatePerspective(Mathf::HalfPi, 1.0f, 10.0f, light->range);
			Frustum lightFrustum;
			activeLights.back().view = view;
			activeLights.back().proj = proj;
			lightFrustum.SetFromMatrix(view * Matrix4f::CreateOrthographic(light->range * 2, light->range * 2, -light->range, light->range));
			std::atomic_int counter = 0;

			if (DebugDrawSettings.doCulling)
			{
				cell.Query(lightFrustum, activeLights.back().inView);
			}
			else
			{
				activeLights.back().inView = drawThese;
			}


			numLights++;
		}
		break;
		default:
			break;
		}

		//if we have more thatn 8 lights we might miss the directional one....
		if (numLights >= 8)
		{
			break;
		}
	}



	std::vector<DrawData> drawTheseOpaques;
	drawTheseOpaques.reserve(2000);
	std::vector<DrawData> drawTheseNonOpaques;
	drawTheseNonOpaques.reserve(2000);

	for (DrawData entity : drawThese)
	{
		Geometry* locGeometry = entity.geometry;
		bool hasNonOpaque = false;
		bool hasOpaque = false;
		MaterialInterface* material = locGeometry->materials[locGeometry->mesh->myElements[entity.elementIndex].materialIndex].get();

		if (material->GetBlendMode() != BlendMode::Opaque)
		{
			hasNonOpaque = true;
		}
		else
		{
			hasOpaque = true;
		}
		locGeometry->SetVisible(true);

		if (hasNonOpaque)
		{
			drawTheseNonOpaques.emplace_back(entity);
		}
		if (hasOpaque)
		{
			drawTheseOpaques.emplace_back(entity);
		}

		if (ANY_DEBUG && DebugDrawSettings.drawBounds)
		{
			Vector4f sphere = locGeometry->GetBoundingSphereWorldSpace();
			Vector3f center = sphere.ToXYZ();
			float radius = sphere.w;
			DrawSphere(center, radius, { 1,0,0,1 });
		}
	}

	//std::sort(drawTheseOpaques.begin(), drawTheseOpaques.end(), [&aCamera, &aScene](const Entity& a, const Entity& b)
	//	{
	//		const Geometry* geometryA = aScene.GetRegistry()->GetComponent<Geometry>(a);
	//		const Geometry* geometryB = aScene.GetRegistry()->GetComponent<Geometry>(b);
	//		Vector3f centerA = geometryA->mesh->GetBoundingSphere().ToXYZ();
	//		centerA = geometryA->transform.TransformPoint(centerA);
	//		float distA = (centerA - aCamera.GetPosition()).LengthSqr();
	//		Vector3f centerB = geometryB->mesh->GetBoundingSphere().ToXYZ();
	//		centerB = geometryB->transform.TransformPoint(centerB);
	//		float distB = (centerB - aCamera.GetPosition()).LengthSqr();
	//		return distA < distB;
	//	});


	std::ranges::sort(drawTheseNonOpaques, [](const DrawData& a, const DrawData& b)
		{
			float distA = a.distance;
			float distB = b.distance;
			return distA > distB;
		});


	std::vector<const Sampler*> samplers(mySamplers.size());
	for (size_t samplerIndex = 0; samplerIndex < mySamplers.size(); samplerIndex++)
	{
		samplers[samplerIndex] = &mySamplers[samplerIndex];
	}

	inoutCommandList.SetSamplers(samplers.data(), samplers.size(), 0, PipelineStage_VertexShader | PipelineStage_PixelShader);

	inoutCommandList.ClearRenderTarget(myHDRRenderTarget);
	inoutCommandList.SetShaderResource(&myBrdfLUT, 99, PipelineStage_PixelShader);
	inoutCommandList.SetShaderResource(aScene.myEnironmentMap.get(), 98, PipelineStage_PixelShader);
	RenderContext context;

	//camera buffer
	FrameBuffer fb;
	fb.view = aCamera.GetView();
	fb.projection = aCamera.GetProjection();
	fb.inverseView = fb.view.GetInverse(); //Fast should suffice if no scaling...
	fb.inverseProjection = fb.projection.GetInverse();
	fb.cameraPos = aCamera.GetPosition();
	fb.cameraDir = (Vector4f::forward * aCamera.GetView()).ToXYZ();
	fb.width = myRenderSize.x;
	fb.height = myRenderSize.y;
	fb.debugRenderMode = DebugDrawSettings.renderMode;
	fb.totalTime = Time::GetTotalTime();
	fb.deltaTime = Time::GetDeltaTime();

	//Clear all essential basics
	//do ina begin rendering call??
	inoutCommandList.ClearDepthStencil(myDepthStencil);
	inoutCommandList.ClearRenderTarget(myHDRRenderTarget);
	inoutCommandList.ClearRenderTarget(*myRHI.GetBackBuffer());

	std::array<const Texture*, LightBuffer::MAX_FORWARD_LIGHTS> shadowTextures{};
	std::array<const Texture*, LightBuffer::MAX_FORWARD_LIGHTS> shadowCubeTextures{};

	inoutCommandList.BeginEvent("Shadow Pass");
	inoutCommandList.BeginEvent("Directional");
	{

		LightBuffer lightBuffer;
		unsigned numActiveLights = 0;


		if (activeDirectionalLight.light)
		{
			FrameBuffer lightFrameBuffer;
			const Light& light = *activeDirectionalLight.light;
			FillLightData(lightBuffer, numActiveLights, light);

			inoutCommandList.ClearDepthStencil(light.shadowMap);
			inoutCommandList.SetRenderTarget(&light.shadowMap, &light.shadowMap);
			shadowTextures[numActiveLights] = &light.shadowMap;

			int numCascades = lightBuffer.numCascades;
			float startRange = 0.f;
			for (unsigned cascadeIndex = 0; cascadeIndex < static_cast<unsigned>(numCascades); cascadeIndex++)
			{
				Viewport cascadeView = light.shadowMap.GetViewport();
				cascadeView.topLeftX = lightBuffer.uvs[cascadeIndex].x * cascadeView.width + cascadeView.topLeftX;
				cascadeView.topLeftY = lightBuffer.uvs[cascadeIndex].y * cascadeView.height + cascadeView.topLeftY;
				cascadeView.width = lightBuffer.uvs[cascadeIndex].z * cascadeView.width;
				cascadeView.height = lightBuffer.uvs[cascadeIndex].w * cascadeView.height;
				inoutCommandList.SetViewport(cascadeView);

				float endRange = lightBuffer.ranges[cascadeIndex];
				float shadowLengthMult = 6.0f;
				auto [view, proj] = ComputeLightBoundingFrustum(inverseViewProj, light.direction, startRange, endRange, shadowLengthMult);

				Matrix4f locViewProj = activeDirectionalLight.view[cascadeIndex] * activeDirectionalLight.proj[cascadeIndex];
				lightBuffer.lightSpaces[cascadeIndex] = locViewProj * Matrix4f::CreateNDCToTextureSpace(lightBuffer.uvs[cascadeIndex]);


				//debug drawing the boxes
				if (ANY_DEBUG && DebugDrawSettings.drawLights)
				{
					Vector4f colors[] =
					{
						{ 1, 1, 0, 1 },
						{ 0, 1, 0, 1 },
						{ 1, 0, 1, 1 },
						{ 0, 0, 1, 1 },
					};
					Vector3f points[8] =
					{
						{ -1,-1, startRange },
						{ -1, 1, startRange },
						{  1, 1, startRange },
						{  1,-1, startRange },
						{ -1,-1, endRange },
						{ -1, 1, endRange },
						{  1, 1, endRange },
						{  1,-1, endRange }
					};

					auto inverseView = (view * proj).GetInverse();
					//draw camera frustrum
					{
						for (size_t i = 0; i < 8; i++)
						{
							Vector4f p = (points[i].ToXYZ1() * inverseView);
							points[i] = p.ToXYZ() / p.w;
						}
						Vector4f color = colors[cascadeIndex];
						DrawLine(points[0], points[1], color);
						DrawLine(points[1], points[2], color);
						DrawLine(points[2], points[3], color);
						DrawLine(points[3], points[0], color);

						DrawLine(points[0 + 4], points[1 + 4], color);
						DrawLine(points[1 + 4], points[2 + 4], color);
						DrawLine(points[2 + 4], points[3 + 4], color);
						DrawLine(points[3 + 4], points[0 + 4], color);

						DrawLine(points[0], points[0 + 4], color);
						DrawLine(points[1], points[1 + 4], color);
						DrawLine(points[2], points[2 + 4], color);
						DrawLine(points[3], points[3 + 4], color);
					}
				}


				lightFrameBuffer.cameraDir = light.direction;
				lightFrameBuffer.cameraPos = light.position;
				lightFrameBuffer.projection = proj;
				lightFrameBuffer.view = view;
				lightFrameBuffer.width = 0;
				lightFrameBuffer.height = 0;

				//rendering the scene
				{
					inoutCommandList.UpdateConstantBuffer(myFrameBuffer, &lightFrameBuffer, sizeof(FrameBuffer));
					inoutCommandList.SetConstantBuffer(&myFrameBuffer, 0, PipelineStage_VertexShader);
					inoutCommandList.SetPipelineStateObjectOverride(&myShadowPipeline, PipelineStage_PixelShader | PipelineStage_Rasterizer);

					RenderDrawObjects(inoutCommandList, activeDirectionalLight.inView[cascadeIndex]);


				}

			}
			numActiveLights++;
		}

		inoutCommandList.EndEvent();
		inoutCommandList.BeginEvent("Other Lights");
		for (const ActiveLight& activeLight : activeLights)
		{

			FrameBuffer lightFrameBuffer;
			const Light& light = *activeLight.light;

			inoutCommandList.ClearDepthStencil(light.shadowMap);
			inoutCommandList.SetRenderTarget(&light.shadowMap, &light.shadowMap);

			lightFrameBuffer.cameraDir = light.direction;
			lightFrameBuffer.cameraPos = light.position;
			lightFrameBuffer.projection = activeLight.proj;
			lightFrameBuffer.view = activeLight.view;
			lightFrameBuffer.width = 0;
			lightFrameBuffer.height = 0;


			switch (light.type)
			{
			case LightType::Spot:
			{
				shadowTextures[numActiveLights] = &light.shadowMap;

				inoutCommandList.UpdateConstantBuffer(myFrameBuffer, &lightFrameBuffer, sizeof(FrameBuffer));
				inoutCommandList.SetConstantBuffer(&myFrameBuffer, 0, PipelineStage_VertexShader);
				inoutCommandList.SetPipelineStateObjectOverride(&myShadowPipeline, PipelineStage_PixelShader | PipelineStage_Rasterizer);
				RenderDrawObjects(inoutCommandList, activeLight.inView);
				//context.drawOpaque = true;
				//for (size_t i = 0; i < activeLight.inView.size(); i++)
				//{
				//	const Geometry& object = *activeLight.inView[i].geometry;
				//	if (!object.castShadow) continue;
				//	RenderObject(inoutCommandList, context, object);
				//}

				if (ANY_DEBUG && DebugDrawSettings.drawLights)
				{
					PushMatrix(activeLight.view.GetFastInverse());
					DrawCone(light.innerCone, light.range, { 1,1,0,.5f });
					DrawCone(light.outerCone, light.range, { 1,1,0,1 });
					PopMatrix();
				}
			}
			break;
			case LightType::Point:
			{

				shadowCubeTextures[numActiveLights] = &light.shadowMap;

				inoutCommandList.UpdateConstantBuffer(myFrameBuffer, &lightFrameBuffer, sizeof(FrameBuffer));
				inoutCommandList.SetConstantBuffer(&myFrameBuffer, 0, PipelineStage_VertexShader | PipelineStage_GeometryShader);
				inoutCommandList.SetPipelineStateObjectOverride(&myShadowPipeline, PipelineStage_PixelShader | PipelineStage_GeometryShader | PipelineStage_Rasterizer);
				RenderDrawObjects(inoutCommandList, activeLight.inView);
				//context.drawOpaque = true;
				//for (size_t i = 0; i < activeLight.inView.size(); i++)
				//{
				//	const Geometry& object = *activeLight.inView[i].geometry;
				//	if (!object.castShadow) continue;
				//	RenderObject(inoutCommandList, context, object);
				//}
				if (ANY_DEBUG && DebugDrawSettings.drawLights)
				{
					DrawSphere(light.position, light.range, { 1,1,0,1 });
				}
			}
			break;
			default:
				continue;
			}

			numActiveLights++;


		}


		inoutCommandList.SetRenderTarget(nullptr);


		inoutCommandList.ClearPipelineStateObjectOverride();
	}

	inoutCommandList.EndEvent();
	inoutCommandList.EndEvent();


	/////////////////////
	// DEFERRED
	//

	{
		inoutCommandList.BeginEvent("Deferred Pass");


		inoutCommandList.UpdateConstantBuffer(myFrameBuffer, &fb, sizeof(FrameBuffer));
		inoutCommandList.SetConstantBuffer(&myFrameBuffer, 0, PipelineStage_VertexShader | PipelineStage_GeometryShader | PipelineStage_PixelShader);

		for (int i = 0; i < GBuffer::NumGBufferTargets; i++)
		{
			inoutCommandList.ClearRenderTarget(myGBuffer.GetTextures()[i]);
		}

		inoutCommandList.SetRenderTargets(GBuffer::NumGBufferTargets, myGBuffer.GetTextures(), &myDepthStencil);

		context.materialChanged = true;
		context.drawOpaque = true;

		inoutCommandList.BeginEvent("Render to GBuffer");

		//for (DrawData entity : drawTheseOpaques)
		//{
		//	const Geometry& object = *entity.geometry;
		//	RenderObject(inoutCommandList, context, object);
		//}
		RenderDrawObjects(inoutCommandList, drawTheseOpaques);
		inoutCommandList.ClearPipelineStateObjectOverride();

		inoutCommandList.EndEvent();

		////place to do the decals
		//{
		//	//unset depth stencil from target so we can read from it as a resource (keep gbuffer)
		//	inoutCommandList.SetRenderTargets(myGBuffer.NumGBufferTargets, myGBuffer.GetTextures(), nullptr);
		//	inoutCommandList.SetShaderResource(&myDepthStencil, 3, PipelineStage_PixelShader);
		//	//bind the decal pipeline
		//	//draw quads? instacing?? later???
		//}
		//do the lights....


		bool doDeferredLights = true;
		inoutCommandList.SetRenderTarget(&myHDRRenderTarget, nullptr);


		//////////////////
		// DEBUG PASSES
		//

		if (ANY_DEBUG && fb.debugRenderMode > 0)
		{
			inoutCommandList.BeginEvent("Debug Deferred Render Pipeline");
			inoutCommandList.SetPipelineStateObject(myDebugPipeline);
			doDeferredLights = false;
			switch (static_cast<DebugRenderMode>(fb.debugRenderMode))
			{
			case DebugRenderMode::Albedo:
				inoutCommandList.SetMarker("Debug Render Albedo");
				inoutCommandList.SetShaderResource(&myGBuffer.GetTextures()[0], 0, PipelineStage_PixelShader);
				inoutCommandList.Draw(4);
				ImGui::Text("Debug Render Mode: Albedo");
				break;

			case DebugRenderMode::Roughness:
				inoutCommandList.SetMarker("Debug Render Deferred Roughness");
				inoutCommandList.SetShaderResource(&myGBuffer.GetTextures()[2], 0, PipelineStage_PixelShader);
				inoutCommandList.Draw(4);
				ImGui::Text("Debug Render Mode: Roughness");
				break;

			case DebugRenderMode::Metallic:
				inoutCommandList.SetMarker("Debug Render Deferred Metalness");
				inoutCommandList.SetShaderResource(&myGBuffer.GetTextures()[2], 0, PipelineStage_PixelShader);
				inoutCommandList.Draw(4);
				ImGui::Text("Debug Render Mode: Metalness");
				break;

			case DebugRenderMode::AmbientOcclusionTextures:
				inoutCommandList.SetMarker("Debug Render Deferred Ambient Occlusion");
				inoutCommandList.SetShaderResource(&myGBuffer.GetTextures()[2], 0, PipelineStage_PixelShader);
				inoutCommandList.Draw(4);
				ImGui::Text("Debug Render Mode: Ambient Occlusion Textures");
				break;

			case DebugRenderMode::AmbientOcclusionScreen:
				ImGui::Text("Debug Render Mode: Ambient Occlusion Screenspace");
				break;

			case DebugRenderMode::NormalsTangent:
				inoutCommandList.SetMarker("Debug Render Deferred Normals Tangent Space");
				inoutCommandList.SetShaderResource(&myGBuffer.GetTextures()[1], 0, PipelineStage_PixelShader);
				inoutCommandList.Draw(4);
				ImGui::Text("Debug Render Mode: Normals, Tangent Space");
				break;

			case DebugRenderMode::NormalsWorld:
				inoutCommandList.SetMarker("Debug Render Deferred Normals World Space");
				inoutCommandList.SetShaderResource(&myGBuffer.GetTextures()[1], 0, PipelineStage_PixelShader);
				inoutCommandList.Draw(4);
				ImGui::Text("Debug Render Mode: Normals, World Space");
				break;

			case DebugRenderMode::Shadows:

				inoutCommandList.SetMarker("Debug Render Shadows");
				inoutCommandList.SetRenderTargets(0, nullptr, nullptr);

				inoutCommandList.ClearRenderTarget(myGBuffer.GetTextures()[0], { .5f,.5f,.5f,1.0f });

				ImGui::Text("Debug Render Mode: Shadows");
				doDeferredLights = true;
				break;

			case DebugRenderMode::None:
			case DebugRenderMode::Count:
			default:
				break;
			}
		}

		inoutCommandList.ClearPipelineStateObjectOverride();
		const Texture* gBuffer[GBuffer::NumGBufferTargets];
		for (int i = 0; i < GBuffer::NumGBufferTargets; i++)
		{
			gBuffer[i] = &myGBuffer.GetTextures()[i];
		}
		inoutCommandList.SetShaderResources(gBuffer, GBuffer::NumGBufferTargets, 20, PipelineStage_PixelShader);
		inoutCommandList.SetShaderResource(&myDepthStencil, DepthSlot, PipelineStage_PixelShader);


		//////////////
		// VBAO 
		//

		if (DebugDrawSettings.doSSAO)
		{
			inoutCommandList.BeginEvent("VBAO");
			inoutCommandList.SetPipelineStateObject(myAOPipeline);
			inoutCommandList.SetRenderTarget(&myAOTexture, nullptr);
			inoutCommandList.Draw(4);
			inoutCommandList.SetRenderTarget(&myHDRRenderTarget, nullptr);
			inoutCommandList.SetShaderResource(&myAOTexture, 69, PipelineStage_PixelShader);
			inoutCommandList.EndEvent();
		}
		else
		{
			inoutCommandList.ClearRenderTarget(myAOTexture, { 1,1,1,1 }); //set to white
			inoutCommandList.SetShaderResource(&myAOTexture, 69, PipelineStage_PixelShader);
		}

		if (doDeferredLights)
		{
			inoutCommandList.BeginEvent("Deferred Lighting");
			inoutCommandList.SetRenderTarget(&myHDRRenderTarget, nullptr);
			inoutCommandList.SetShaderResource(&myDepthStencil, DepthSlot, PipelineStage_PixelShader);

			//inoutCommandList.SetShaderResources(shadowTex.data(), shadowTex.size(), 101, PipelineStage_PixelShader);
			//inoutCommandList.SetShaderResources(shadowCubeTex.data(), shadowCubeTex.size(), 109, PipelineStage_PixelShader);

			inoutCommandList.BeginEvent("Deferred Directional Lighting");
			inoutCommandList.SetPipelineStateObject(myDeferredDirLightPipeline);
			if (activeDirectionalLight.light)
			{
				const Texture* dirLightTex = &activeDirectionalLight.light->shadowMap;
				inoutCommandList.SetShaderResources(&dirLightTex, 1, 101, PipelineStage_PixelShader);

				float ranges[]{ .950f,.990f,.998f, 1.0f }; //later allow this to be set

				LightBuffer lightBuffer;

				lightBuffer.lights[0].type = static_cast<unsigned>(activeDirectionalLight.light->type);
				lightBuffer.lights[0].color = activeDirectionalLight.light->color;
				lightBuffer.lights[0].direction = activeDirectionalLight.light->direction.GetNormalized();
				lightBuffer.lights[0].position = activeDirectionalLight.light->position;
				lightBuffer.lights[0].intensity = activeDirectionalLight.light->intensity;
				lightBuffer.numCascades = activeDirectionalLight.light->numCascades;
				lightBuffer.numActiveLights = 1;

				Vector4f uv[4]
				{
					{0,0,.5f,.5f},{.5f,0,.5f,.5f},{0,.5f,.5f,.5f},{.5f,.5f,.5f,.5f}
				};



				unsigned numCascades = activeDirectionalLight.light->numCascades;
				if (numCascades <= 1) {
					numCascades = 1;
					uv[0] = { 0, 0, 1, 1 }; //use the whole
					ranges[0] = 1; //maybe dont override this if we want shorder shadows 
				}
				else if (numCascades > 4)
				{
					numCascades = 4;
					LOG("CSM greater than 4 not allowed, doing 4...");
				}
				memcpy_s(lightBuffer.ranges, sizeof(float) * 4, ranges, sizeof(float) * 4);
				memcpy_s(lightBuffer.uvs, sizeof(Vector4f) * 4, uv, sizeof(Vector4f) * 4);
				for (unsigned cascadeIndex = 0; cascadeIndex < numCascades; cascadeIndex++)
				{
					float endRange = ranges[cascadeIndex];
					auto [view, proj] = ComputeLightBoundingFrustum(inverseViewProj, activeDirectionalLight.light->direction, 0, endRange, 6);
					lightBuffer.lights[0].viewProjectionTexture = view * proj * Matrix4f::CreateNDCToTextureSpace(uv[cascadeIndex]);
					lightBuffer.lightSpaces[cascadeIndex] = lightBuffer.lights[0].viewProjectionTexture;
				}

				inoutCommandList.UpdateConstantBuffer(myLightBuffer, &lightBuffer, sizeof(LightBuffer));
				inoutCommandList.SetConstantBuffer(&myLightBuffer, 4, PipelineStage_PixelShader);

				inoutCommandList.Draw(4);
				inoutCommandList.EndEvent();
			}

			for (const auto& activeLight : activeLights)
			{
				LightBuffer lightBuffer;
				FillLightData(lightBuffer, 0, *activeLight.light);

				switch (activeLight.light->type)
				{
				case LightType::Spot:
					inoutCommandList.BeginEvent("Deferred Spot Light");
					inoutCommandList.SetPipelineStateObject(myDeferredSpotLightPipeline);
					inoutCommandList.SetShaderResource(&activeLight.light->shadowMap, 101, PipelineStage_PixelShader);
					lightBuffer.lights[0].viewProjectionTexture = activeLight.view * activeLight.proj * Matrix4f::CreateNDCToTextureSpace();
					break;
				case LightType::Point:
					inoutCommandList.BeginEvent("Deferred Point Light");
					inoutCommandList.SetPipelineStateObject(myDeferredPointLightPipeline);
					inoutCommandList.SetShaderResource(&activeLight.light->shadowMap, 109, PipelineStage_PixelShader);
					lightBuffer.lights[0].viewProjectionTexture = Matrix4f::Identity;
					break;
				default:
					assert(false);
					break;
				}

				inoutCommandList.UpdateConstantBuffer(myLightBuffer, &lightBuffer, sizeof(LightBuffer));
				inoutCommandList.SetConstantBuffer(&myLightBuffer, 4, PipelineStage_PixelShader);

				inoutCommandList.Draw(4);
				inoutCommandList.EndEvent();
			}


			inoutCommandList.SetMarker("Deferred Ambient Light");
			inoutCommandList.SetPipelineStateObject(myDeferredAmbientLightPipeline);
			inoutCommandList.Draw(4);


			inoutCommandList.SetShaderResource(nullptr, DepthSlot, PipelineStage_PixelShader);
			inoutCommandList.EndEvent();
		}




		inoutCommandList.EndEvent();
	}




	////////////////////
	// FORWARD
	//
	inoutCommandList.SetRenderTarget(nullptr, nullptr); //woop
	inoutCommandList.BeginEvent("Forward Pass");

	inoutCommandList.UpdateConstantBuffer(myFrameBuffer, &fb, sizeof(FrameBuffer));
	inoutCommandList.SetConstantBuffer(&myFrameBuffer, 0, PipelineStage_VertexShader | PipelineStage_PixelShader);

	inoutCommandList.SetRenderTarget(&myHDRRenderTarget, &myDepthStencil);
	inoutCommandList.SetShaderResources(shadowTextures.data(), Math<size_t>::Min(shadowTextures.size(), LightBuffer::MAX_FORWARD_LIGHTS), 101, PipelineStage_PixelShader);
	inoutCommandList.SetShaderResources(shadowCubeTextures.data(), Math<size_t>::Min(shadowCubeTextures.size(), LightBuffer::MAX_FORWARD_LIGHTS), 109, PipelineStage_PixelShader);

	//fill light buffer
	{
		LightBuffer lightBuffer;
		unsigned numActiveLights = 0;
		if (activeDirectionalLight.light)
		{
			const Light& light = *activeDirectionalLight.light;
			FillLightData(lightBuffer, numActiveLights, light);
			unsigned numCascades = lightBuffer.numCascades;
			for (unsigned cascadeIndex = 0; cascadeIndex < numCascades; cascadeIndex++)
			{
				Matrix4f viewProj1 = activeDirectionalLight.view[cascadeIndex] * activeDirectionalLight.proj[cascadeIndex];
				lightBuffer.lightSpaces[cascadeIndex] = viewProj1 * Matrix4f::CreateNDCToTextureSpace(lightBuffer.uvs[cascadeIndex]);
			}
			numActiveLights++;
		}

		for (const ActiveLight& activeLight : activeLights)
		{
			const Light& light = *activeLight.light;
			FillLightData(lightBuffer, numActiveLights, light);
			switch (light.type)
			{
			case LightType::Spot:
				lightBuffer.lights[numActiveLights].viewProjectionTexture = activeLight.view * activeLight.proj * Matrix4f::CreateNDCToTextureSpace();
				break;
			case LightType::Point:
				lightBuffer.lights[numActiveLights].viewProjectionTexture = Matrix4f::Identity;
				break;
			default:
				continue;
			}
			numActiveLights++;
			if (numActiveLights >= LightBuffer::MAX_FORWARD_LIGHTS)
			{
				break;
			}
		}

		lightBuffer.numActiveLights = numActiveLights;
		inoutCommandList.UpdateConstantBuffer(myLightBuffer, &lightBuffer, sizeof(LightBuffer));
		inoutCommandList.SetConstantBuffer(&myLightBuffer, 4, PipelineStage_PixelShader);

	}



	context = {};
	context.drawOpaque = false;
	for (DrawData drawData : drawTheseNonOpaques)
	{
		RenderObject(inoutCommandList, context, drawData);
	}

	inoutCommandList.BeginEvent("Particles Pass");

	for (const auto& particleSystem : aScene.GetComponents<ParticleSystem>())
	{
		Matrix4f parent = particleSystem->GetEntity()->GetTransform()->GetModelToWorld();
		for (auto& particleEmitter : particleSystem->myEmitters)
		{
		
			ObjectBuffer ob;
			ob.objectToWorld = particleEmitter.GetObjectToWorld(&parent);
			ob.worldInvT = ob.objectToWorld;
			ob.hasBones = false;
			ob.isInstanced = false;
			//ob.
			inoutCommandList.UpdateConstantBuffer(myObjectBuffer, &ob, sizeof(ObjectBuffer));
			inoutCommandList.SetConstantBuffer(&myObjectBuffer, 1, PipelineStage_VertexShader | PipelineStage_GeometryShader | PipelineStage_PixelShader);

			if (!particleEmitter.vertexBuffer.IsValid())
			{
				myRHI.CreateDynamicVertexBuffer("Particles",particleEmitter.particles.size() * sizeof(ParticleVertex), sizeof(ParticleVertex), particleEmitter.vertexBuffer);
			}
			inoutCommandList.UpdateBuffer(particleEmitter.vertexBuffer, particleEmitter.particles.data(), particleEmitter.particles.size() * sizeof(ParticleVertex));
			inoutCommandList.SetVertexBuffer(&particleEmitter.vertexBuffer);
			
			inoutCommandList.SetPipelineStateObject(*particleEmitter.pipeline);
			//std::array<const Texture*, Material::MAX_MATERIAL_TEXTURE_COUNT> textures{};
			//for (unsigned textureIndex = 0; textureIndex < Material::MAX_MATERIAL_TEXTURE_COUNT; textureIndex++)
			//{
			//	const auto& texture = particleEmitter.
			//	if (texture)
			//	{
			//		textures[textureIndex] = texture.get();
			//	}
			//}
			//inoutCommandList.SetShaderResources(textures.data(), textures.size(), 0, PipelineStage_PixelShader);
			inoutCommandList.Draw(static_cast<unsigned>(particleEmitter.particles.size()));
		}
	}
	inoutCommandList.EndEvent();







	///////////////////
	// BLOOM
	//

	if (Input::IsKeyPressed(KeyCode::Numpad5))
	{
		DebugDrawSettings.doBloom = !DebugDrawSettings.doBloom;
	}

	if (fb.debugRenderMode == 0 && myNumBloomSamples > 0 && myNumBloomSamples < myBloomTextures.size() && DebugDrawSettings.doBloom)
	{
		inoutCommandList.BeginEvent("BLOOOOOM");

		inoutCommandList.SetPipelineStateObject(myBloomDownsamplePipeline);
		inoutCommandList.SetRenderTarget(&myBloomTextures[0], nullptr);
		inoutCommandList.SetShaderResource(&myHDRRenderTarget, 0, PipelineStage_PixelShader);
		inoutCommandList.Draw(4);

		for (unsigned i = 0; i < myNumBloomSamples; i++)
		{
			inoutCommandList.SetRenderTarget(&myBloomTextures[i + 1]);
			inoutCommandList.SetShaderResource(&myBloomTextures[i], 0, PipelineStage_PixelShader);
			inoutCommandList.Draw(4);
		}

		inoutCommandList.SetPipelineStateObject(myBloomUpsamplePipeline);

		for (unsigned i = myNumBloomSamples; i > 0; i--)
		{
			inoutCommandList.SetShaderResource(nullptr, 0, PipelineStage_PixelShader);
			inoutCommandList.SetRenderTarget(&myBloomTextures[i - 1]);
			inoutCommandList.SetShaderResource(&myBloomTextures[i], 0, PipelineStage_PixelShader);
			inoutCommandList.Draw(4);
		}

		inoutCommandList.SetPipelineStateObject(myBloomApplyPipeline);
		inoutCommandList.SetRenderTarget(&myHDRRenderTarget);
		inoutCommandList.SetShaderResource(&myBloomTextures[0], 0, PipelineStage_PixelShader);
		inoutCommandList.Draw(4);

		inoutCommandList.EndEvent();
	}


	inoutCommandList.EndEvent();
	inoutCommandList.BeginEvent("Line Pass");
	{
		inoutCommandList.SetRenderTarget(&myHDRRenderTarget);
		inoutCommandList.SetPipelineStateObject(myLinePipeline);
		inoutCommandList.SetShaderResource(&myDepthStencil, DepthSlot, PipelineStage_PixelShader);
		const size_t vertCount = myLines.size();
		for (size_t i = 0; i < vertCount; i += MAX_LINE_VERTS)
		{
			size_t remaining = vertCount - i;
			size_t numVertsToDraw = Math<size_t>::Min(remaining, MAX_LINE_VERTS);
			inoutCommandList.UpdateBuffer(myLineBuffer, myLines.data() + i, numVertsToDraw * sizeof(SimpleVertex));
			inoutCommandList.SetVertexBuffer(&myLineBuffer);
			inoutCommandList.Draw(static_cast<unsigned>(numVertsToDraw));
		}

		myLines.clear();
	}
	inoutCommandList.EndEvent();

	// ==========================================
	// SPRITE PASS
	// ==========================================
	if (!mySpriteInstances.empty())
	{
		inoutCommandList.BeginEvent("Sprite Pass");
		inoutCommandList.SetRenderTarget(&myHDRRenderTarget, nullptr);


		CU::Vector2i screenSize = Engine::window->GetClientSize();
		float targetWidth = static_cast<float>(screenSize.x);
		float targetHeight = static_cast<float>(screenSize.y);
		mySpriteMutex.lock();
		for (SpriteInstanceData& sprite : mySpriteInstances)
		{
			if (!sprite.isVisible) 
			{
				continue;
			}

			if (sprite.IsDirty)
			{
				if (sprite.Position == Vector2f() || sprite.Size == Vector2f())
				{
					LOG_ERROR("Sprite \"{}\" has a null size or position", sprite.Name);
					continue;
				}

				float posX = sprite.Position.x;
				float posY = sprite.Position.y;
				float sizeX = sprite.Size.x;
				float sizeY = sprite.Size.y;
				float z = sprite.Zorder;

				auto TransformPoint = [targetWidth, targetHeight](float x, float y, float zVal) {
					float ndcX = (x / targetWidth) * 2.0f - 1.0f;
					float ndcY = (y / targetHeight) * -2.0f + 1.0f;
					float ndcZ = zVal;
					return Vector4f(ndcX, ndcY, ndcZ, 1.0f);
					};

				Vector4f p0 = TransformPoint(posX, posY + sizeY, z);
				Vector4f p1 = TransformPoint(posX, posY, z);
				Vector4f p2 = TransformPoint(posX + sizeX, posY + sizeY, z);
				Vector4f p3 = TransformPoint(posX + sizeX, posY, z);

				sprite.myVertices.resize(6);
				sprite.myVertices[0] = { .position = p0, .color = {1,1,1,1}, .boneIDs = {0,0,0,0}, .boneWeights = {0,0,0,0}, .normal = {0,0,0}, .tangent = {0,0,0}, .uv0 = {0.0f, 1.0f}, .uv1 = {0,0} };
				sprite.myVertices[1] = { .position = p1, .color = {1,1,1,1}, .boneIDs = {0,0,0,0}, .boneWeights = {0,0,0,0}, .normal = {0,0,0}, .tangent = {0,0,0}, .uv0 = {0.0f, 0.0f}, .uv1 = {0,0} };
				sprite.myVertices[2] = { .position = p2, .color = {1,1,1,1}, .boneIDs = {0,0,0,0}, .boneWeights = {0,0,0,0}, .normal = {0,0,0}, .tangent = {0,0,0}, .uv0 = {1.0f, 1.0f}, .uv1 = {0,0} };
				sprite.myVertices[3] = { .position = p2, .color = {1,1,1,1}, .boneIDs = {0,0,0,0}, .boneWeights = {0,0,0,0}, .normal = {0,0,0}, .tangent = {0,0,0}, .uv0 = {1.0f, 1.0f}, .uv1 = {0,0} };
				sprite.myVertices[4] = { .position = p1, .color = {1,1,1,1}, .boneIDs = {0,0,0,0}, .boneWeights = {0,0,0,0}, .normal = {0,0,0}, .tangent = {0,0,0}, .uv0 = {0.0f, 0.0f}, .uv1 = {0,0} };
				sprite.myVertices[5] = { .position = p3, .color = {1,1,1,1}, .boneIDs = {0,0,0,0}, .boneWeights = {0,0,0,0}, .normal = {0,0,0}, .tangent = {0,0,0}, .uv0 = {1.0f, 0.0f}, .uv1 = {0,0} };

				sprite.myIndices = { 0, 1, 2, 3, 4, 5 };

				if (!sprite.myVertexBuffer.IsValid())
				{
					if (!myRHI.CreateVertexBuffer(sprite.Name, sprite.myVertices, sprite.myVertexBuffer))
					{
						LOG("Failed to create vertex buffer for Sprite: {}", sprite.Name);
					}
				}

				if (!sprite.myIndexBuffer.IsValid())
				{
					if (!myRHI.CreateIndexBuffer(sprite.Name, sprite.myIndices, sprite.myIndexBuffer))
					{
						LOG("Failed to create index buffer for Sprite: {}", sprite.Name);
					}
				}

				sprite.IsDirty = false;
			}

			if (!sprite.myVertexBuffer.IsValid() || !sprite.myIndexBuffer.IsValid())
			{
				LOG_ERROR("Sprite \"{}\" has a invalid Vertex Buffer or Index Buffer", sprite.Name);
				continue;
			}



			context.currentMaterial = sprite.Material.get();
			context.drawOpaque = sprite.Material->GetBlendMode() != BlendMode::Alpha;

			std::vector<const Texture*> textures(Material::MAX_MATERIAL_TEXTURE_COUNT);
			for (unsigned textureIndex = 0; textureIndex < Material::MAX_MATERIAL_TEXTURE_COUNT; textureIndex++)
			{
				const auto& texture = sprite.Material->GetTexture(textureIndex);
				if (texture)
				{
					textures[textureIndex] = texture.get();
				}
			}
			inoutCommandList.SetShaderResources(textures.data(), textures.size(), 0, PipelineStage_VertexShader | PipelineStage_PixelShader);
			//we really only want to change the pipeline when Material change, not material instance... 
			const PipelineStateObject* materialPipeline = &sprite.Material->GetPipeline();
			context.currentPipeline = materialPipeline;
			inoutCommandList.SetPipelineStateObject(*materialPipeline);
			if (context.currentMaterial->HasParameters())
			{

				if (context.currentMaterial->IsMaterialDataDirty())
				{
					context.currentMaterial->RefreshMaterialData();
				}

				inoutCommandList.UpdateConstantBuffer(myMaterialBuffer, context.currentMaterial->GetParameterDataBlock(), Material::MATERIAL_BUFFER_SIZE);
				inoutCommandList.SetConstantBuffer(&myMaterialBuffer, 3, PipelineStage_VertexShader | PipelineStage_PixelShader);
			}


			inoutCommandList.SetVertexBuffer(&sprite.myVertexBuffer);
			inoutCommandList.SetIndexBuffer(&sprite.myIndexBuffer);
			inoutCommandList.DrawIndexed(static_cast<unsigned>(sprite.myIndices.size()), 0);
		}
		mySpriteMutex.unlock();
		inoutCommandList.EndEvent();
		inoutCommandList.SetRenderTarget(nullptr);
	}

	// ==========================================
	// UI / TEXT PASS (UPDATED)
	// ==========================================


	if (myTextWidget != nullptr && DebugDrawSettings.doHUD)
	{
		inoutCommandList.BeginEvent("UI / Text Pass");
		{
			if (!myTextWidget)
			{
				LOG("CRASH PREVENTED: myTextWidget is null!");
				inoutCommandList.EndEvent();
				return;
			}

			if (!myTextWidget->myMaterial)
			{
				LOG("CRASH PREVENTED: myTextWidget->myMaterial is null!");
				inoutCommandList.EndEvent();
				return;
			}

			if (myTextWidget->myIsDirty)
			{
				myTextWidget->RebuildGeometry();

				std::string vxBufferName = std::format("{}_VX", myTextWidget->myName);
				myRHI.CreateVertexBuffer(vxBufferName, myTextWidget->myVertices, myTextWidget->myVertexBuffer);
				std::string pxBufferName = std::format("{}_PX", myTextWidget->myName);
				myRHI.CreateIndexBuffer(pxBufferName, myTextWidget->myIndecies, myTextWidget->myIndexBuffer);

				myTextWidget->myIsDirty = false;
			}

			if (!myTextWidget->myVertexBuffer.IsValid() || !myTextWidget->myIndexBuffer.IsValid())
			{
				LOG("CRASH PREVENTED: Text vertex or index buffer is invalid/not created!");
				inoutCommandList.EndEvent();
				return;
			}

			if (myTextWidget->myVertices.empty() || myTextWidget->myIndecies.empty())
			{
				inoutCommandList.EndEvent();
				return;
			}

			inoutCommandList.SetRenderTarget(&myHDRRenderTarget, nullptr);

			ObjectBuffer ob;
			ob.objectToWorld = myTextWidget->GetTextRenderMatrix();
			ob.worldInvT = myTextWidget->GetTextRenderMatrix();
			ob.hasBones = false;

			inoutCommandList.UpdateConstantBuffer(myObjectBuffer, &ob, sizeof(ObjectBuffer));
			inoutCommandList.SetConstantBuffer(&myObjectBuffer, 1, PipelineStage_VertexShader | PipelineStage_PixelShader);

			inoutCommandList.SetPipelineStateObject(myTextWidget->myMaterial->GetPipeline());

			if (myTextWidget->myMaterial->HasParameters())
			{
				if (myTextWidget->myMaterial->IsMaterialDataDirty())
				{
					myTextWidget->myMaterial->RefreshMaterialData();
				}

				inoutCommandList.UpdateConstantBuffer(myMaterialBuffer, myTextWidget->myMaterial->GetParameterDataBlock(), Material::MATERIAL_BUFFER_SIZE);
				inoutCommandList.SetConstantBuffer(&myMaterialBuffer, 3, PipelineStage_VertexShader | PipelineStage_PixelShader);
			}

			std::vector<const Texture*> textures(Material::MAX_MATERIAL_TEXTURE_COUNT);
			for (unsigned textureIndex = 0; textureIndex < Material::MAX_MATERIAL_TEXTURE_COUNT; textureIndex++)
			{
				const auto& texture = myTextWidget->myMaterial->GetTexture(textureIndex);
				if (texture)
				{
					textures[textureIndex] = texture.get();
				}
			}
			inoutCommandList.SetShaderResources(textures.data(), textures.size(), 0, PipelineStage_VertexShader | PipelineStage_PixelShader);

			inoutCommandList.SetVertexBuffer(&myTextWidget->myVertexBuffer);
			inoutCommandList.SetIndexBuffer(&myTextWidget->myIndexBuffer);

			if (myTextWidget->myVertexBuffer.IsValid() && myTextWidget->myIndexBuffer.IsValid())
			{
				inoutCommandList.DrawIndexed(static_cast<unsigned>(myTextWidget->myIndecies.size()), 0);
			}
			else
			{
				LOG("ERROR: Attempted to draw text widget, but buffers are invalid!");
			}
		}
		inoutCommandList.EndEvent();
	}

	if (static_cast<DebugRenderMode>(fb.debugRenderMode) == DebugRenderMode::AmbientOcclusionScreen)
	{
		DrawRenderTargetToBackBuffer(inoutCommandList, myAOTexture);
	}
	else
	{
		DrawRenderTargetToBackBuffer(inoutCommandList, myHDRRenderTarget);
	}

}

void Renderer::RenderDrawObjects(GraphicsCommandList& inoutCommandList, const std::vector<DrawData>& aDrawObjects)
{
	if (aDrawObjects.empty()) return;


	RenderContext renderContext2;

	if (!DebugDrawSettings.doAutoInstancing)
	{
		for (const DrawData& drawObject : aDrawObjects)
		{
			RenderObject(inoutCommandList, renderContext2, drawObject);
		}
		return;
	}

	size_t count = 0;
	size_t startIndex = 0;
	MaterialInterface* currentMaterial = nullptr;
	Mesh* currentMesh = nullptr;
	int currentElementIndex = 0;



	for (size_t i = 0; i < aDrawObjects.size(); i++)
	{

		const DrawData& currentObject = aDrawObjects[i];
		const Geometry& currentGeomerty = *currentObject.geometry;

		int materialIndex = currentGeomerty.mesh->myElements[currentObject.elementIndex].materialIndex;

		currentMaterial = currentGeomerty.materials.empty() ? &myDefaultMaterial : currentGeomerty.materials[materialIndex].get();
		currentMesh = currentGeomerty.mesh.get();
		currentElementIndex = currentObject.elementIndex;

		startIndex = i;
		count = 0;
		myInstanceData[count++] = currentGeomerty.GetObjectToWorldMatrix(); //add to batch
		for (size_t lookAhead = i + 1; lookAhead < aDrawObjects.size(); lookAhead++)
		{
			const DrawData& nextObject = aDrawObjects[lookAhead];
			const Geometry& nextGeomerty = *nextObject.geometry;
			int nextMaterialIndex = nextGeomerty.mesh->myElements[nextObject.elementIndex].materialIndex;
			MaterialInterface* nextMaterial = nextGeomerty.materials.empty() ? &myDefaultMaterial : nextGeomerty.materials[nextMaterialIndex].get();
			Mesh* nextMesh = nextGeomerty.mesh.get();

			bool hasBones = !nextMesh->GetSkeleton().bones.empty();
			hasBones = hasBones && nextMaterial->GetBlendMode() == BlendMode::Opaque; //also has to be opaque I think... or sorting goes out the window

			//if the next thing has the same things we can add this to batch
			if (!hasBones && currentMesh == nextMesh && currentMaterial == nextMaterial && nextObject.elementIndex == currentElementIndex)
			{
				myInstanceData[count] = nextGeomerty.GetObjectToWorldMatrix(); //add to batch
				count++;
				i++; //skip this one in the outer loop
			}
			else
			{
				break;
			}
		}


		//the next element does not match, so we need to draw the current batch
		// we cannot assume we can batch as each skeleton might be unique
		if (count <= 1) //what what == 0
		{
			RenderObject(inoutCommandList, renderContext2, currentObject);
		}
		else
		{
			inoutCommandList.UpdateBuffer(myInstanceBuffer, myInstanceData, sizeof(Matrix4f) * count);
			inoutCommandList.SetStructuredBuffer(&myInstanceBuffer, 17, PipelineStage_VertexShader);
			RenderInstanced(inoutCommandList, renderContext2, count, &aDrawObjects[startIndex]);
		}

	}
}

void Renderer::RenderInstanced(GraphicsCommandList& inoutCommandList, RenderContext& inoutContext, size_t aDrawObjectsCount, const DrawData* aDrawObjects)
{
	if (aDrawObjectsCount < 1) return;
	const DrawData& object = aDrawObjects[0];
	const Geometry& geomerty = *object.geometry;
	int materialIndex = geomerty.mesh->myElements[object.elementIndex].materialIndex;
	MaterialInterface* material = object.geometry->materials.empty() ? nullptr : object.geometry->materials[materialIndex].get();
	if (material == nullptr)
	{
		material = &myDefaultMaterial;
	}


	Mesh* mesh = object.geometry->mesh.get();

	if (!PrepareMeshForRendering(*mesh)) return;

	ObjectBuffer ob;
	ob.objectToWorld = geomerty.GetObjectToWorldMatrix();
	ob.worldInvT = ob.objectToWorld;
	ob.hasBones = !mesh->GetSkeleton().bones.empty();
	ob.entityId = 0;// geomerty.GetEntity()->index;
	ob.isSelected = 0;//ob.entityId == selectedId;
	ob.isInstanced = true;

	inoutCommandList.UpdateConstantBuffer(myObjectBuffer, &ob, sizeof(ObjectBuffer));
	inoutCommandList.SetConstantBuffer(&myObjectBuffer, 1, PipelineStage_VertexShader | PipelineStage_PixelShader);



	if (inoutContext.currentMesh != mesh)
	{
		inoutContext.currentMesh = mesh;
		inoutCommandList.SetVertexBuffer(&mesh->myVertexBuffer);
		inoutCommandList.SetIndexBuffer(&mesh->myIndexBuffer);
	}
	if (inoutContext.currentMaterial != material)
	{
		inoutContext.materialChanged = false;
		inoutContext.currentMaterial = material;
		if (inoutContext.currentMaterial->HasParameters())
		{

			if (inoutContext.currentMaterial->IsMaterialDataDirty())
			{
				inoutContext.currentMaterial->RefreshMaterialData();
			}

			inoutCommandList.UpdateConstantBuffer(myMaterialBuffer, inoutContext.currentMaterial->GetParameterDataBlock(), Material::MATERIAL_BUFFER_SIZE);
			inoutCommandList.SetConstantBuffer(&myMaterialBuffer, 3, PipelineStage_VertexShader | PipelineStage_PixelShader);
		}
		std::array<const Texture*, Material::MAX_MATERIAL_TEXTURE_COUNT> textures{};
		for (unsigned textureIndex = 0; textureIndex < Material::MAX_MATERIAL_TEXTURE_COUNT; textureIndex++)
		{
			const auto& texture = inoutContext.currentMaterial->GetTexture(textureIndex);
			if (texture)
			{
				textures[textureIndex] = texture.get();
			}
		}
		inoutCommandList.SetShaderResources(textures.data(), textures.size(), 0, PipelineStage_VertexShader | PipelineStage_PixelShader);
		const PipelineStateObject* materialPipeline = &inoutContext.currentMaterial->GetPipeline();
		if (inoutContext.currentPipeline != materialPipeline)
		{
			inoutContext.currentPipeline = materialPipeline;
			inoutCommandList.SetPipelineStateObject(*inoutContext.currentPipeline);
		}
	}


	unsigned indexCount = mesh->myElements[object.elementIndex].indexCount;
	unsigned indexOffset = mesh->myElements[object.elementIndex].indexOffset;
	inoutCommandList.DrawIndexedInstanced(indexCount, static_cast<unsigned>(aDrawObjectsCount), indexOffset);
}


bool Renderer::CreateTextureTargets()
{
	auto size = myRenderSize.ToType<unsigned>();

	RETURN_FALSE_IF_FALSE(myRHI.CreateTexture("HDRBuffer", size.x, size.y, 1, LayoutFormat::R16G16B16A16_float, BindFlags::RenderTarget | BindFlags::ShaderResource, myHDRRenderTarget));
	RETURN_FALSE_IF_FALSE(myRHI.CreateDepthStencil("Default", size, myDepthStencil));
	RETURN_FALSE_IF_FALSE(myRHI.CreateGBuffer("GBuffer", size.x, size.y, myGBuffer));

	for (int i = 0; i < myBloomTextures.size(); i++)
	{
		float scale = 1.0f / static_cast<float>(pow(2, i + 1));

		RETURN_FALSE_IF_FALSE(myRHI.CreateTexture(
			std::format("BloomTexture{}", i),
			static_cast<unsigned>(myRenderSize.x * scale), static_cast<unsigned>(myRenderSize.y * scale), 1,
			LayoutFormat::R16G16B16A16_float,
			BindFlags::RenderTarget | BindFlags::ShaderResource,
			myBloomTextures[i]));
	}

	RETURN_FALSE_IF_FALSE(myRHI.CreateTexture("AO Texture", size.x, size.y, 1, LayoutFormat::R16G16B16A16_float, BindFlags::RenderTarget | BindFlags::ShaderResource, myAOTexture));

	return true;
}

bool Renderer::CreatePipelines()
{
	/*
	General structure for each pipeline:
	if shader compiles, create pipeline
	if pipeline creation fails, log and report failure (log maybe already done by create func)
	if shader compilation fails, report failure (log is already done by Compile func)
	*/
	bool hasFailed = false;

	ShaderCompileDescription defaultDescription;
	defaultDescription.shaderRoot = myShaderRoot;
	defaultDescription.compileDebug = ANY_DEBUG;
	defaultDescription.type = ShaderType::Pixel;

	//Tonemap copy
	{
		Shader pixelShader;

		ShaderCompileDescription description = defaultDescription;
		description.filePath = PostProcessingPath / "TonemapCopy_PS.hlsl";

		if (myRHI.CompileShader(description, pixelShader))
		{
			PipelineStateDescription pipelineDesc;

			pipelineDesc.name = "TonemapCopyPipeline";
			pipelineDesc.topology = Topology::TriangleList;
			pipelineDesc.vertexShader.bytecode = INTERNAL_Copy_VS_ByteCode;
			pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Copy_VS_ByteCode);
			pipelineDesc.pixelShader.bytecode = pixelShader.GetDataPtr();
			pipelineDesc.pixelShader.bytecodeSize = pixelShader.GetDataSize();

			if (!myRHI.CreatePipelineStateObject(pipelineDesc, myTonemapCopyPipeline))
			{
				LOG("Failed to create {}", pipelineDesc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	// Bloom downsample
	{
		Shader pixelShader;

		ShaderCompileDescription description = defaultDescription;
		description.filePath = PostProcessingPath / "BloomDownsample_PS.hlsl";

		if (myRHI.CompileShader(description, pixelShader))
		{

			PipelineStateDescription pipelineDesc;

			pipelineDesc.name = "BloomDownsamplePipeline";
			pipelineDesc.topology = Topology::TriangleStrip;
			pipelineDesc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			pipelineDesc.pixelShader.bytecode = pixelShader.GetDataPtr();
			pipelineDesc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			pipelineDesc.blendMode = BlendMode::Opaque;

			if (!myRHI.CreatePipelineStateObject(pipelineDesc, myBloomDownsamplePipeline))
			{
				LOG("Failed to create {}", pipelineDesc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	// Bloom upsample
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = PostProcessingPath / "BloomUpsample_PS.hlsl";
		if (myRHI.CompileShader(description, pixelShader))
		{

			PipelineStateDescription pipelineDesc;

			pipelineDesc.name = "BloomUpsamplePipeline";
			pipelineDesc.topology = Topology::TriangleStrip;
			pipelineDesc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			pipelineDesc.pixelShader.bytecode = pixelShader.GetDataPtr();
			pipelineDesc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			pipelineDesc.blendMode = BlendMode::Additive;

			if (!myRHI.CreatePipelineStateObject(pipelineDesc, myBloomUpsamplePipeline))
			{
				LOG("Failed to create BloomUpsamplePipeline");
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	// Bloom apply
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = PostProcessingPath / "BloomApply_PS.hlsl";
		if (myRHI.CompileShader(description, pixelShader))
		{
			PipelineStateDescription pipelineDesc;

			pipelineDesc.name = "BloomApplyPipeline";
			pipelineDesc.topology = Topology::TriangleStrip;
			pipelineDesc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			pipelineDesc.pixelShader.bytecode = pixelShader.GetDataPtr();
			pipelineDesc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			pipelineDesc.blendMode = BlendMode::Additive;

			if (!myRHI.CreatePipelineStateObject(pipelineDesc, myBloomApplyPipeline))
			{
				LOG("Failed to create BloomApplyPipeline");
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	{
		//TODO: (Jack) fix

		PipelineStateDescription pipelineDesc;

		pipelineDesc.name = "LinePipeline";
		pipelineDesc.topology = Topology::LineList;
		pipelineDesc.vertexShader.bytecode = INTERNAL_Lines_VS_ByteCode;
		pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Lines_VS_ByteCode);
		pipelineDesc.pixelShader.bytecode = INTERNAL_Lines_PS_ByteCode;
		pipelineDesc.pixelShader.bytecodeSize = sizeof(INTERNAL_Lines_PS_ByteCode);
		pipelineDesc.inputLayoutElements = SimpleVertex::GetDescription();
		if (!myRHI.CreatePipelineStateObject(pipelineDesc, myLinePipeline))
		{
			LOG("Failed to create LinePipeline");
			hasFailed = true;
		}
	}

	//shadow pipeline
	{

		PipelineStateDescription desc;
		desc.name = "ShadowOverride";
		desc.geometryShader.bytecode = INTERNAL_CubeShadow_GS_ByteCode;
		desc.geometryShader.bytecodeSize = sizeof(INTERNAL_CubeShadow_GS_ByteCode);
		desc.topology = Topology::TriangleList;
		desc.rasterizerStateDescription.cullMode = CullMode::Front;
		if (!myRHI.CreatePipelineStateObject(desc, myShadowPipeline))
		{
			LOG("Failed to create ShadowOverridePipeline");
			hasFailed = true;
		}
	}


	//deferred ambient light
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = LightingPath / "DeferredAmbientLight_PS.hlsl";
		if (myRHI.CompileShader(description, pixelShader))
		{
			PipelineStateDescription desc;
			desc.name = "DeferredAmbientlLight";
			desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			desc.pixelShader.bytecode = pixelShader.GetDataPtr();
			desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			desc.blendMode = BlendMode::Additive;
			desc.topology = Topology::TriangleStrip;
			if (!myRHI.CreatePipelineStateObject(desc, myDeferredAmbientLightPipeline))
			{
				LOG("Failed to create DeferredAmbientLightPipeline");
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	//deferred dir light
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = LightingPath / "DeferredDirectionalLight_PS.hlsl";
		if (myRHI.CompileShader(description, pixelShader))
		{
			PipelineStateDescription desc;
			desc.name = "DeferredDirectionalLight";
			desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			desc.pixelShader.bytecode = pixelShader.GetDataPtr();
			desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			desc.blendMode = BlendMode::Additive;
			desc.topology = Topology::TriangleStrip;
			if (!myRHI.CreatePipelineStateObject(desc, myDeferredDirLightPipeline))
			{
				LOG("Failed to create {}", desc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	//deferred point light
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = LightingPath / "DeferredPointLight_PS.hlsl";
		if (myRHI.CompileShader(description, pixelShader))
		{
			PipelineStateDescription desc;
			desc.name = "DeferredPointLight";
			desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			desc.pixelShader.bytecode = pixelShader.GetDataPtr();
			desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			desc.blendMode = BlendMode::Additive;
			desc.topology = Topology::TriangleStrip;
			if (!myRHI.CreatePipelineStateObject(desc, myDeferredPointLightPipeline))
			{
				LOG("Failed to create {}", desc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	//deferred spot light
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = LightingPath / "DeferredSpotLight_PS.hlsl";
		if (myRHI.CompileShader(description, pixelShader))
		{


			PipelineStateDescription desc;
			desc.name = "DeferredSpotLight";
			desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			desc.pixelShader.bytecode = pixelShader.GetDataPtr();
			desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			desc.blendMode = BlendMode::Additive;
			desc.topology = Topology::TriangleStrip;
			if (!myRHI.CreatePipelineStateObject(desc, myDeferredSpotLightPipeline))
			{
				LOG("Failed to create {}", desc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	// Debug Pipeline
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = shaderUtilPath / "DebugCopy_PS.hlsl";

		if (myRHI.CompileShader(description, pixelShader))
		{


			PipelineStateDescription pipelineDesc;

			pipelineDesc.name = "DebugPipeline";
			pipelineDesc.topology = Topology::TriangleStrip;
			pipelineDesc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			pipelineDesc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			pipelineDesc.pixelShader.bytecode = pixelShader.GetDataPtr();
			pipelineDesc.pixelShader.bytecodeSize = pixelShader.GetDataSize();

			if (!myRHI.CreatePipelineStateObject(pipelineDesc, myDebugPipeline))
			{
				LOG("Failed to create {}", pipelineDesc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	// Volumetric fog
	//{
	//	Shader pixelShader;
	//	std::filesystem::path shaderPath = myShaderRoot / "VolumetricFog_PS.hlsl";
	//	if (myRHI.CompileShader(ShaderType::Pixel, shaderPath, pixelShader, ANY_DEBUG))
	//	{

	//		PipelineStateDescription desc;
	//		desc.name = "VolumetricFogPipeline";
	//		desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
	//		desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
	//		desc.pixelShader.bytecode = pixelShader.GetDataPtr();
	//		desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
	//		desc.blendMode = BlendMode::Additive;
	//		desc.topology = Topology::TriangleStrip;
	//		if (!myRHI.CreatePipelineStateObject(desc, myVolumetricFogPipeline))
	//		{
	//			LOG("Failed to create {}", desc.name);
	//			hasFailed = true;
	//		}
	//	}
	//	else
	//	{
	//		hasFailed = true;
	//	}
	//}

	// VBAO
	{
		Shader pixelShader;
		ShaderCompileDescription description = defaultDescription;
		description.filePath = PostProcessingPath / "VBAO_PS.hlsl";

		if (myRHI.CompileShader(description, pixelShader))
		{

			PipelineStateDescription desc;
			desc.name = "VBAO Pipeline";
			desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
			desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
			desc.pixelShader.bytecode = pixelShader.GetDataPtr();
			desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
			desc.blendMode = BlendMode::Opaque;
			desc.topology = Topology::TriangleStrip;
			if (!myRHI.CreatePipelineStateObject(desc, myAOPipeline))
			{
				LOG("Failed to create {}", desc.name);
				hasFailed = true;
			}
		}
		else
		{
			hasFailed = true;
		}
	}

	// Edge-Aware Upsample
	//{
	//	Shader pixelShader;
	//	std::filesystem::path shaderPath = myShaderRoot / "EdgeAwareUpsample_PS.hlsl";
	//	if (myRHI.CompileShader(ShaderType::Pixel, shaderPath, pixelShader, ANY_DEBUG))
	//	{

	//		PipelineStateDescription desc;
	//		desc.name = "EdgeAwareUpsample";
	//		desc.vertexShader.bytecode = INTERNAL_Quad_VS_ByteCode;
	//		desc.vertexShader.bytecodeSize = sizeof(INTERNAL_Quad_VS_ByteCode);
	//		desc.pixelShader.bytecode = pixelShader.GetDataPtr();
	//		desc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
	//		desc.blendMode = BlendMode::Opaque;
	//		desc.topology = Topology::TriangleStrip;
	//		if (!myRHI.CreatePipelineStateObject(desc, myEdgeAwareUpsamplePipeline))
	//		{
	//			LOG("Failed to create {}", desc.name);
	//			hasFailed = true;
	//		}
	//	}
	//	else
	//	{
	//		hasFailed = true;
	//	}
	//}

	return !hasFailed;
}

const std::filesystem::path& Renderer::GetShaderRoot() const
{
	return myShaderRoot;
}

void Renderer::RenderObject(GraphicsCommandList& inoutCommandList, RenderContext& inoutContext, const DrawData& aDrawData) const
{
	ObjectBuffer ob;

	const Geometry& geomerty = *aDrawData.geometry;
	const Mesh* mesh = aDrawData.geometry->mesh.get();

	if (inoutContext.currentGeometry != aDrawData.geometry)
	{
		inoutContext.currentGeometry = aDrawData.geometry;
		if (!PrepareMeshForRendering(*mesh)) return;


		ob.objectToWorld = geomerty.GetObjectToWorldMatrix();
		ob.worldInvT = ob.objectToWorld;
		ob.hasBones = !mesh->GetSkeleton().bones.empty();
		ob.entityId = 0;
		ob.isSelected = 0;

		inoutCommandList.UpdateConstantBuffer(myObjectBuffer, &ob, sizeof(ObjectBuffer));
		inoutCommandList.SetConstantBuffer(&myObjectBuffer, 1, PipelineStage_VertexShader | PipelineStage_PixelShader);

		if (ob.hasBones)
		{
			const Matrix4f* animData = geomerty.GetAnimationData() ? geomerty.GetAnimationData() : Geometry::IdentitySkeleton;
			inoutCommandList.UpdateConstantBuffer(myBoneBuffer, animData, sizeof(Matrix4f) * 128);
			inoutCommandList.SetConstantBuffer(&myBoneBuffer, 2, PipelineStage_VertexShader | PipelineStage_PixelShader);
		}

	}

	if (inoutContext.currentMesh != mesh)
	{
		inoutContext.currentMesh = mesh;
		inoutCommandList.SetVertexBuffer(&mesh->myVertexBuffer);
		inoutCommandList.SetIndexBuffer(&mesh->myIndexBuffer);
	}
	unsigned materialIndex = mesh->myElements[aDrawData.elementIndex].materialIndex;
	MaterialInterface* elementMaterial = geomerty.materials.size() > materialIndex ? geomerty.materials[materialIndex].get() : nullptr;


	if (elementMaterial != inoutContext.currentMaterial)
	{
		inoutContext.currentMaterial = elementMaterial;
		inoutContext.materialChanged = true;
	}
	if (!inoutContext.currentMaterial)
	{
		inoutContext.currentMaterial = &myDefaultMaterial;
		inoutContext.materialChanged = true;
	}

	if (inoutContext.materialChanged)
	{
		inoutContext.materialChanged = false;
		if (inoutContext.currentMaterial->HasParameters())
		{

			if (inoutContext.currentMaterial->IsMaterialDataDirty())
			{
				inoutContext.currentMaterial->RefreshMaterialData();
			}

			inoutCommandList.UpdateConstantBuffer(myMaterialBuffer, inoutContext.currentMaterial->GetParameterDataBlock(), Material::MATERIAL_BUFFER_SIZE);
			inoutCommandList.SetConstantBuffer(&myMaterialBuffer, 3, PipelineStage_VertexShader | PipelineStage_PixelShader);
		}

		std::array<const Texture*, Material::MAX_MATERIAL_TEXTURE_COUNT> textures{};
		for (unsigned textureIndex = 0; textureIndex < Material::MAX_MATERIAL_TEXTURE_COUNT; textureIndex++)
		{
			const auto& texture = inoutContext.currentMaterial->GetTexture(textureIndex);
			if (texture)
			{
				textures[textureIndex] = texture.get();
			}
		}
		inoutCommandList.SetShaderResources(textures.data(), textures.size(), 0, PipelineStage_VertexShader | PipelineStage_PixelShader);
		const PipelineStateObject* materialPipeline = &inoutContext.currentMaterial->GetPipeline();

		if (inoutContext.currentPipeline != materialPipeline)
		{
			inoutContext.currentPipeline = materialPipeline;
			inoutCommandList.SetPipelineStateObject(*materialPipeline);
		}
	}

	unsigned indexCount = mesh->myElements[aDrawData.elementIndex].indexCount;
	unsigned indexOffset = mesh->myElements[aDrawData.elementIndex].indexOffset;

	inoutCommandList.DrawIndexed(indexCount, indexOffset);

}

bool Renderer::PrepareMeshForRendering(const Mesh& aMesh) const
{
	if (!aMesh.myVertexBuffer.IsValid())
	{
		if (!myRHI.CreateVertexBuffer(aMesh.GetName(), aMesh.myVertices, aMesh.myVertexBuffer))
		{
			LOG("Failed to create vertex buffer for mesh: {}", aMesh.myName);
			return false;
		}
	}

	if (!aMesh.myIndexBuffer.IsValid())
	{
		if (!myRHI.CreateIndexBuffer(aMesh.GetName(), aMesh.myIndices, aMesh.myIndexBuffer))
		{
			LOG("Failed to create index buffer for mesh: {}", aMesh.myName);
			return false;
		}
	}

	return true;
}

bool Renderer::PrepareUIForRendering(const SpriteInstanceData& anSpriteInstanceData) const
{
	if (!anSpriteInstanceData.myVertexBuffer.IsValid())
	{
		if (!myRHI.CreateVertexBuffer(anSpriteInstanceData.Name, anSpriteInstanceData.myVertices, anSpriteInstanceData.myVertexBuffer))
		{
			LOG("Failed to create vertex buffer for mesh: {}", anSpriteInstanceData.Name);
			return false;
		}
	}
	if (!anSpriteInstanceData.myIndexBuffer.IsValid())
	{
		if (!myRHI.CreateIndexBuffer(anSpriteInstanceData.Name, anSpriteInstanceData.myIndices, anSpriteInstanceData.myIndexBuffer))
		{
			LOG("Failed to create index buffer for mesh: {}", anSpriteInstanceData.Name);
			return false;
		}
	}

	return true;
}

void Renderer::DrawRenderTargetToBackBuffer(const GraphicsCommandList& inoutCommandList, const Texture& aRenderTarget) const
{
	Vector4f screen{ 1.f,1.f,0.f,0.f };
	Viewport vp;
	Vector2f size = myRHI.GetClientSize().ToType<float>();
	vp.width = size.x;
	vp.height = size.y;

	if (!myCopyStreched)
	{
		const Vector2f& renderSize = myRenderSize;
		float aspect = size.x / size.y;
		float renderAspect = renderSize.x / renderSize.y;
		if (aspect > renderAspect)
		{
			screen.x = (1.f / aspect) * renderAspect;
			screen.y = 1.0f;

			//vp.topLeftX = 0.0f;
			vp.width = screen.x * size.x;
			vp.height = screen.y * size.y;
			vp.topLeftX = (size.x - vp.width) * 0.5f;
		}
		else
		{
			screen.x = 1.0f;
			screen.y = aspect * (1.f / renderAspect);
			vp.width = screen.x * size.x;
			vp.height = screen.y * size.y;
			vp.topLeftY = (size.y - vp.height) * 0.5f;
		}
	}

	// debug

	bool tonemap = DebugDrawSettings.renderMode < 1;

	if (tonemap && DebugDrawSettings.doTonemap)
	{
		inoutCommandList.SetPipelineStateObject(myTonemapCopyPipeline); //samplers are in pipelines in vulkan?
	}
	else
	{
		inoutCommandList.SetPipelineStateObject(myCopyPipeline); //samplers are in pipelines in vulkan?
	}

	inoutCommandList.SetRenderTarget(myRHI.GetBackBuffer());
	inoutCommandList.SetSampler(&myCopySampler, 0, PipelineStage_PixelShader); //TODO se över detta... samplern....
	inoutCommandList.SetShaderResource(&aRenderTarget, 0, PipelineStage_PixelShader);
	inoutCommandList.SetViewport(vp);
	inoutCommandList.Draw(3);
}

void Renderer::Present() const
{
	myRHI.Present();
}

void Renderer::AddSpriteInstance(const SpriteInstanceData& aSprite)
{
	mySpriteMutex.lock();
	mySpriteInstances.push_back(aSprite);
	mySpriteMutex.unlock();
}

void Renderer::ClearSprites()
{
	mySpriteMutex.lock();
	mySpriteInstances.clear();
	mySpriteMutex.unlock();
}

void Renderer::RemoveSpriteInstance(const std::string& aName)
{
	mySpriteMutex.lock();
	std::erase_if(mySpriteInstances, [&](const SpriteInstanceData& sprite) {
		return sprite.Name == aName;
		});
	mySpriteMutex.unlock();
}

void Renderer::SetSpriteVisibility(const std::string& aName, bool aIsVisible)
{
	for (auto& sprite : mySpriteInstances)
	{
		if (sprite.Name == aName)
		{
			if (sprite.isVisible != aIsVisible)
			{
				sprite.isVisible = aIsVisible;
				sprite.IsDirty = true;
			}
			break;
		}
	}
}

bool Renderer::GetSpriteVisibility(const std::string& aName)
{
	for (auto& sprite : mySpriteInstances)
	{
		if (sprite.Name == aName)
		{
			return sprite.isVisible;
		}
	}
	return false;
}

void Renderer::SetAllSpritesVisible(bool aIsVisible)
{
	for (auto& sprite : mySpriteInstances)
	{
		if (sprite.isVisible != aIsVisible)
		{
			sprite.isVisible = aIsVisible;
			sprite.IsDirty = true;
		}
	}
}

bool Renderer::CreateMaterial(const MaterialDescription& aDescription, Material& outMaterial) const
{
	//check validity
	{
		bool hasError = false;
		if (aDescription.name.empty())
		{
			LOG("Missing name on material");
			hasError = true;
		}
		if (aDescription.blendMode == BlendMode::None)
		{
			LOG("Invalid blend mode on material: {}", aDescription.name);
			hasError = true;
		}
		if (aDescription.domain == MaterialDomain::None)
		{
			LOG("Invalid domain on material: {}", aDescription.name);
			hasError = true;
		}
		if (aDescription.shadingModel == ShadingModel::None)
		{
			LOG("Invalid shading model on material: {}", aDescription.name);
			hasError = true;
		}
		if (hasError)
		{
			return false;
		}
	}

	{
		Shader vsShader;
		Shader psShader;
		ShaderReflectionInfo vsShaderInfo;
		ShaderReflectionInfo psShaderInfo;
		std::string replaceWith = aDescription.materialShaderCode.string();
		auto replace = [&replaceWith](std::string& inoutHeader)
			{
				if (!replaceWith.empty() && inoutHeader == "material.hlsli")
				{
					inoutHeader = replaceWith;
					return true;
				}
				return false;
			};


		{
			const std::filesystem::path& path = myMaterialDomainShaders.at(aDescription.domain);

			//RETURN_FALSE_IF_FALSE(myRHI.CompileShader(ShaderType::Vertex, path, vsShader));


			ShaderCompileDescription desc;
			desc.type = ShaderType::Vertex;
			desc.filePath = path;
			desc.shaderRoot = myShaderRoot;
			desc.compileDebug = true;
			desc.onIncludeCallback = replace;

			if (!myRHI.CompileShader(desc, vsShader))
			{
				Logger::Log(LogVerbosity::Error, "Create Material Fail - {} \n", aDescription.name);
				return false;
			}
			RETURN_FALSE_IF_FALSE(ShaderReflector::Reflect(vsShader.GetDataPtr(), vsShader.GetDataSize(), vsShaderInfo));
		}

		{
			std::filesystem::path path;
			if (aDescription.blendMode == BlendMode::Alpha)
			{
				path = myMaterialShadingModelShaders.at(aDescription.shadingModel).ForwardRendering;
			}
			else
			{
				path = myMaterialShadingModelShaders.at(aDescription.shadingModel).DeferredRendering;
			}
			//RETURN_FALSE_IF_FALSE(myRHI.CompileShader(ShaderType::Pixel, path, psShader));

			ShaderCompileDescription desc;
			desc.type = ShaderType::Pixel;
			desc.filePath = path;
			desc.shaderRoot = myShaderRoot;
			desc.compileDebug = true;
			desc.onIncludeCallback = replace;

			if (!myRHI.CompileShader(desc, psShader))
			{
				Logger::Log(LogVerbosity::Error, "Create Material Fail - {}", aDescription.name);
				return false;
			}
			RETURN_FALSE_IF_FALSE(ShaderReflector::Reflect(psShader.GetDataPtr(), psShader.GetDataSize(), psShaderInfo));
		}


		const std::string materialBufferName = "MaterialBuffer";

		ShaderReflectionInfo* materialBufferSource = nullptr;
		if (vsShaderInfo.constantBufferNameToIndex.contains(materialBufferName))
		{
			materialBufferSource = &vsShaderInfo;
		}
		else if (psShaderInfo.constantBufferNameToIndex.contains(materialBufferName))
		{
			materialBufferSource = &psShaderInfo;
		}

		std::memset(outMaterial.myData, 0, Material::MATERIAL_BUFFER_SIZE);

		if (materialBufferSource)
		{
			const ShaderReflectionInfo::ConstantBufferInfo& cbInfo = materialBufferSource->constantBuffers[materialBufferSource->constantBufferNameToIndex.at(materialBufferName)];
			for (size_t memberIndex = 0; memberIndex < cbInfo.members.size(); memberIndex++)
				//for (const auto& member: cbInfo.Members)
			{
				const auto& member = cbInfo.members[memberIndex];
				MaterialParameterInfo param;
				param.name = member.name;
				param.type = static_cast<MaterialParameterType>(member.type); //this maybe should be loocked over?
				param.size = member.size;
				param.offset = member.offset;
				param.index = memberIndex;
				std::memcpy(outMaterial.myData + param.offset, member.defaultValue, param.size);

				outMaterial.myParameterNameToIndex.emplace(param.name, static_cast<unsigned>(outMaterial.myParameters.size()));
				outMaterial.myParameters.emplace_back(std::move(param));
			}
		}



		PipelineStateDescription desc;
		desc.name = aDescription.name;
		desc.vertexShader.bytecode = vsShader.GetDataPtr();
		desc.vertexShader.bytecodeSize = vsShader.GetDataSize();
		desc.pixelShader.bytecode = psShader.GetDataPtr();
		desc.pixelShader.bytecodeSize = psShader.GetDataSize();
		desc.inputLayoutElements = Vertex::GetDescription();
		desc.topology = Topology::TriangleList;
		desc.rasterizerStateDescription.cullMode = aDescription.cullMode;
		desc.blendMode = aDescription.blendMode;


		PipelineStateObject pso;

		if (!myRHI.CreatePipelineStateObject(desc, pso))
		{
			Logger::Log(LogVerbosity::Error, "Failed to create pipeline for material {}", aDescription.name);
			return false;
		}


		CreateMaterialTextureSlots(vsShaderInfo, outMaterial);
		CreateMaterialTextureSlots(psShaderInfo, outMaterial);

		//depth pipeline
		PipelineStateObject depthPSO;
		{
			desc.name = std::format("{}_DepthVersion", aDescription.name);
			desc.pixelShader.bytecode = nullptr;
			desc.pixelShader.bytecodeSize = 0;
			desc.rasterizerStateDescription.cullMode = CullMode::Front;
			desc.blendMode = BlendMode::Opaque;
			//desc.rasterizerStateDescription.fillMode = FillMode::Solid;
			//desc.
			if (!myRHI.CreatePipelineStateObject(desc, depthPSO))
			{
				Logger::Log(LogVerbosity::Error, "Failed to create depth pipeline for material {}", aDescription.name);
				return false;
			}
		}

		PipelineStateObject depthCubePSO;
		{


			desc.name = std::format("{}_DepthCubeVersion", aDescription.name);
			desc.pixelShader.bytecode = nullptr;
			desc.pixelShader.bytecodeSize = 0;
			desc.geometryShader.bytecode = INTERNAL_CubeShadow_GS_ByteCode;
			desc.geometryShader.bytecodeSize = sizeof(INTERNAL_CubeShadow_GS_ByteCode);
			desc.blendMode = BlendMode::Opaque;
			//to facilitate hot reload
			//Shader gsShader;
			//bool compiled = myRHI.CompileShader(ShaderType::Geometry, "../Source/Engine/Shaders/CubeShadow_GS.hlsl", gsShader, true);
			//if (compiled) 
			//{
			//	desc.geometryShader.bytecode = gsShader.GetDataPtr();
			//	desc.geometryShader.bytecodeSize = gsShader.GetDataSize();
			//}

			desc.rasterizerStateDescription.cullMode = CullMode::None;
			//desc.rasterizerStateDescription.fillMode = FillMode::Solid;
			//desc.
			if (!myRHI.CreatePipelineStateObject(desc, depthCubePSO))
			{
				Logger::Log(LogVerbosity::Error, "Failed to create depth pipeline for material {}", aDescription.name);
				return false;
			}
		}

		outMaterial.myDescription = aDescription;
		//outMaterial.myName = aDescription.name;
		outMaterial.myPipeline = pso;
	}

	return true;
}

bool Renderer::LoadTextureFromFile(const std::filesystem::path& aPath, Texture& outTexture) const
{
	if (!std::filesystem::exists(aPath))
	{
		Logger::Log(LogVerbosity::Error, "No Texture path {}", aPath.generic_string());
		return false;
	}

	std::ifstream file(aPath, std::ios::binary | std::ios::ate);
	if (!file)
	{
		Logger::Log(LogVerbosity::Error, "Failed to load texture {}", aPath.generic_string());
		return false;
	}

	const std::streamsize size = file.tellg();
	file.seekg(0, std::ios::beg);

	std::vector<uint8_t> fileData(size);
	file.read(reinterpret_cast<char*>(fileData.data()), size);
	file.close();

	return myRHI.CreateTexture(aPath.stem().string(), fileData.data(), fileData.size(), outTexture);
}

void Renderer::SetRenderSize(Vector2u aSize)
{
	if (aSize.x == 0) return;
	if (aSize.y == 0) return;
	Vector2f renderSize = aSize.ToType<float>();
	if (renderSize != myRenderSize)
	{
		myRenderSize = renderSize;
		CreateTextureTargets();

	}
}

CommonUtilities::Vector2u Renderer::GetRenderSize() const
{
	return myRenderSize.ToType<unsigned>();
}

void Renderer::DrawLine(const Vector3f& aFrom, const Vector3f& aTo, const Vector4f aColor)
{
	Vector4f from = aFrom.ToXYZ1();
	Vector4f to = aTo.ToXYZ1();
	if (!myLineTransforms.empty())
	{
		from = from * myLineTransforms.back();
		to = to * myLineTransforms.back();
	}
	myLines.push_back({ from, aColor });
	myLines.push_back({ to, aColor });
}

void Renderer::DrawCone(float aAngle, float aRange, const Vector4f aColor)
{
	const float r = aRange * Mathf::Tan(aAngle / 2.f);
	const float N = 32;
	const float theta = Mathf::TwoPi / N;
	Vector3f p0 = { r, 0, aRange };
	for (float steps = 1; steps <= N; steps++)
	{
		float x = r * Mathf::Cos(steps * theta);
		float y = r * Mathf::Sin(steps * theta);
		Vector3f p1 = { x, y, aRange };
		DrawLine(p0, p1, aColor);
		p0 = p1;
	}
	Vector3f orig = { 0, 0, 0 };
	DrawLine(orig, { r, 0, aRange }, aColor);
	DrawLine(orig, { 0, r, aRange }, aColor);
	DrawLine(orig, { 0, -r, aRange }, aColor);
	DrawLine(orig, { -r, 0, aRange }, aColor);
}

void Renderer::DrawAABB(const CommonUtilities::Vector3f& aMin, const CommonUtilities::Vector3f& aMax, const CommonUtilities::Vector4f aColor)
{
	Vector3f points[8] =
	{
		{  aMin.x, aMin.y, aMin.z },
		{  aMin.x, aMax.y, aMin.z },
		{  aMax.x, aMax.y, aMin.z },
		{  aMax.x, aMin.y, aMin.z },
		{  aMin.x, aMin.y, aMax.z },
		{  aMin.x, aMax.y, aMax.z },
		{  aMax.x, aMax.y, aMax.z },
		{  aMax.x, aMin.y, aMax.z }
	};


	const Vector4f& color = aColor;
	DrawLine(points[0], points[1], color);
	DrawLine(points[1], points[2], color);
	DrawLine(points[2], points[3], color);
	DrawLine(points[3], points[0], color);

	DrawLine(points[0 + 4], points[1 + 4], color);
	DrawLine(points[1 + 4], points[2 + 4], color);
	DrawLine(points[2 + 4], points[3 + 4], color);
	DrawLine(points[3 + 4], points[0 + 4], color);

	DrawLine(points[0], points[0 + 4], color);
	DrawLine(points[1], points[1 + 4], color);
	DrawLine(points[2], points[2 + 4], color);
	DrawLine(points[3], points[3 + 4], color);

}

void Renderer::DrawTexture(GraphicsCommandList& anList, std::vector<Texture>& someTextures)
{
	if (someTextures.empty())
	{
		return;
	}
	const Texture& tex = someTextures[0];
	Vector4f screen{ 1.f,1.f,0.f,0.f };
	Viewport vp;
	Vector2f size = myRHI.GetClientSize().ToType<float>();
	vp.width = size.x;
	vp.height = size.y;

	const Vector2f& renderSize = myRenderSize;
	float aspect = size.x / size.y;
	float renderAspect = renderSize.x / renderSize.y;
	if (aspect > renderAspect)
	{
		screen.x = (1.f / aspect) * renderAspect;
		screen.y = 1.0f;

		//vp.topLeftX = 0.0f;
		vp.width = screen.x * size.x * (1.0f / 0.8888888f);
		vp.height = screen.y * size.y;
		vp.topLeftX = (size.x - vp.width) * 0.5f;
	}
	else
	{
		screen.x = 1.0f;
		screen.y = aspect * (1.f / renderAspect);
		vp.width = screen.x * size.x * (1.0f / 0.8888888f);
		vp.height = screen.y * size.y;
		vp.topLeftY = (size.y - vp.height) * 0.5f;
		vp.topLeftX = (size.x - vp.width) * 0.5f;
	}
	anList.SetPipelineStateObject(myCopyPipeline);
	anList.SetRenderTarget(myRHI.GetBackBuffer());
	anList.SetSampler(&myCopySampler, 0, PipelineStage_PixelShader);
	anList.SetShaderResource(&tex, 0, PipelineStage_PixelShader);
	anList.SetViewport(vp);
	anList.Draw(3);
}

void Renderer::DrawBox(const CommonUtilities::Vector3f& aExtents, const CommonUtilities::Vector3f& aPosition, const CommonUtilities::Quaternion& aRotation, const CommonUtilities::Vector4f aColor)
{

	Vector3f points[8] =
	{
		{ -aExtents.x,-aExtents.y, aExtents.z },
		{ -aExtents.x, aExtents.y, aExtents.z },
		{  aExtents.x, aExtents.y, aExtents.z },
		{  aExtents.x,-aExtents.y, aExtents.z },
		{ -aExtents.x,-aExtents.y,-aExtents.z },
		{ -aExtents.x, aExtents.y,-aExtents.z },
		{  aExtents.x, aExtents.y,-aExtents.z },
		{  aExtents.x,-aExtents.y,-aExtents.z }
	};


	for (size_t i = 0; i < 8; i++)
	{
		points[i] = points[i] * aRotation + aPosition;
	}
	const Vector4f& color = aColor;
	DrawLine(points[0], points[1], color);
	DrawLine(points[1], points[2], color);
	DrawLine(points[2], points[3], color);
	DrawLine(points[3], points[0], color);

	DrawLine(points[0 + 4], points[1 + 4], color);
	DrawLine(points[1 + 4], points[2 + 4], color);
	DrawLine(points[2 + 4], points[3 + 4], color);
	DrawLine(points[3 + 4], points[0 + 4], color);

	DrawLine(points[0], points[0 + 4], color);
	DrawLine(points[1], points[1 + 4], color);
	DrawLine(points[2], points[2 + 4], color);
	DrawLine(points[3], points[3 + 4], color);


}


void Renderer::DrawSphere(const CommonUtilities::Vector3f& aPosition, float aRadius, const CommonUtilities::Vector4f aColor)
{
	const float& r = aRadius;
	const float N = 32;
	const float theta = Mathf::TwoPi / N;
	Vector3f p0 = { r, 0, 0 };
	for (float steps = 1; steps <= N; steps++)
	{
		float x = r * Mathf::Cos(steps * theta);
		float y = r * Mathf::Sin(steps * theta);
		Vector3f p1 = { x, y, 0 };
		DrawLine(p0 + aPosition, p1 + aPosition, aColor);
		p0 = p1;
	}
	p0 = { r, 0, 0 };
	for (float steps = 1; steps <= N; steps++)
	{
		float x = r * Mathf::Cos(steps * theta);
		float y = r * Mathf::Sin(steps * theta);
		Vector3f p1 = { x, 0, y };
		DrawLine(p0 + aPosition, p1 + aPosition, aColor);
		p0 = p1;
	}
	p0 = { 0, 0, r };
	for (float steps = 1; steps <= N; steps++)
	{
		float x = r * Mathf::Cos(steps * theta);
		float y = r * Mathf::Sin(steps * theta);
		Vector3f p1 = { 0, y, x };
		DrawLine(p0 + aPosition, p1 + aPosition, aColor);
		p0 = p1;
	}
}

void Renderer::PushMatrix(const Matrix4f& aMatrix)
{
	myLineTransforms.push_back(aMatrix);
}
void Renderer::PopMatrix()
{
	myLineTransforms.pop_back();
}

std::pair<Matrix4f, Matrix4f> Renderer::ComputeLightBoundingFrustum(const CommonUtilities::Matrix4f& aViewInverse, const CommonUtilities::Vector3f& aLightDir, const float aNearPercent, const float aFarPercent, const float aZmult)
{
	//const Vector3f box[8] =
	//{
	//	{ -1,-1, 0 },
	//	{ -1, 1, 0 },
	//	{  1, 1, 0 },
	//	{  1,-1, 0 },
	//	{ -1,-1, 1 },
	//	{ -1, 1, 1 },
	//	{  1, 1, 1 },
	//	{  1,-1, 1 }
	//};
	Vector3f points[8] =
	{
		{ -1,-1, aNearPercent },
		{ -1, 1, aNearPercent },
		{  1, 1, aNearPercent },
		{  1,-1, aNearPercent },
		{ -1,-1, aFarPercent },
		{ -1, 1, aFarPercent },
		{  1, 1, aFarPercent },
		{  1,-1, aFarPercent }
	};

	for (size_t i = 0; i < 8; i++)
	{
		Vector4f p = (points[i].ToXYZ1() * aViewInverse);
		points[i] = p.ToXYZ() / p.w;
	}


	Vector3f center;
	for (size_t i = 0; i < 8; i++)
	{
		center += points[i];
	}
	center /= 8.f;
	Vector3f up = Vector3f::up;
	if (Mathf::Abs(aLightDir.Dot(up)) > 0.999f)
	{
		//incase we have light in the same direction as up/down
		up = Vector3f::forward;
	}
	Matrix4f lightView = Matrix4f::CreateLookAt(center, center + aLightDir, up);

	float minX = std::numeric_limits<float>::max();
	float maxX = std::numeric_limits<float>::lowest();
	float minY = std::numeric_limits<float>::max();
	float maxY = std::numeric_limits<float>::lowest();
	float minZ = std::numeric_limits<float>::max();
	float maxZ = std::numeric_limits<float>::lowest();
	for (size_t i = 0; i < 8; i++)
	{
		const auto trf = points[i].ToXYZ1() * lightView;
		minX = Mathf::Min(minX, trf.x);
		maxX = Mathf::Max(maxX, trf.x);
		minY = Mathf::Min(minY, trf.y);
		maxY = Mathf::Max(maxY, trf.y);
		minZ = Mathf::Min(minZ, trf.z);
		maxZ = Mathf::Max(maxZ, trf.z);
	}

	// Tune this parameter according to the scene... kinda useless redo this pls
	const float& zMult = aZmult;
	if (minZ < 0)
	{
		minZ *= zMult;
	}
	else
	{
		minZ /= zMult;
	}
	if (maxZ < 0)
	{
		maxZ /= zMult;
	}
	else
	{
		maxZ *= zMult;
	}

	const Matrix4f lightProjection = Matrix4f::CreateOrthographic(minX, maxX, minY, maxY, minZ, maxZ);
	return { lightView,  lightProjection };
}

void Renderer::CreateMaterialTextureSlots(const ShaderReflectionInfo& aReflectionInfo, Material& inoutMaterial) const
{
	for (const auto& binding : aReflectionInfo.bindings)
	{
		if (binding.type != ShaderBindingType::Texture || binding.slot >= Material::MAX_MATERIAL_TEXTURE_COUNT)
		{
			continue;
		}

		std::string lowerName = binding.name;
		str::ToLower(lowerName);

		if (inoutMaterial.myTextureSlotNameToIndex.contains(lowerName) && inoutMaterial.myTextureSlotNameToIndex.at(lowerName) != binding.slot)
		{
			LOG("Found texture {} in multiple places in material {}! First instance used only!", binding.name, inoutMaterial.GetName());
			continue;
		}

		inoutMaterial.myTextureSlotNameToIndex.emplace(lowerName, binding.slot);
	}
}


Vector2f Renderer::GetScreenToNDC(Vector2f aScreenCoords) const
{
	Vector2f screenSize = myRHI.GetClientSize().ToType<float>();

	float x = aScreenCoords.x;
	float y = aScreenCoords.y;
	float windowWidth = screenSize.x;
	float windowHeight = screenSize.y;
	float x2 = (2.0f * x) / windowWidth - 1.0f;
	float y2 = 1.0f - (2.0f * y) / windowHeight;

	if (!myCopyStreched)
	{
		const Vector2f& renderSize = myRenderSize;
		float aspect = screenSize.x / screenSize.y;
		float renderAspect = renderSize.x / renderSize.y;
		if (aspect > renderAspect)
		{
			float mx = aspect * (1.f / renderAspect); //these are opposite when I create the letter boxing, but why? Still screen to NDC both times? (maybe/almost?????)
			x2 *= mx;
		}
		else
		{
			float my = (1.f / aspect) * renderAspect;
			y2 *= my;
		}
	}

	return { x2, y2 };
}

void Renderer::ExecuteCommandList(const GraphicsCommandList& aCommandList) const
{
	myRHI.ExecuteCommandList(aCommandList);
}

bool Renderer::CreateAFont(const std::filesystem::path& aFontPath, const std::filesystem::path& aFontAtlas, Font& outFont)
{
	LOG("Attempting to load font JSON from: {}", std::filesystem::absolute(aFontPath).generic_string());
	LOG("Attempting to load font Atlas from: {}", std::filesystem::absolute(aFontAtlas).generic_string());

	using namespace nlohmann;
	std::ifstream file(aFontPath.string());
	assert(file.is_open());

	json data;
	file >> data;
	file.close();

	unsigned width = data["atlas"]["width"];
	unsigned height = data["atlas"]["height"];
	float floatWidth = static_cast<float>(width);
	float floatHeight = static_cast<float>(height);
	float lineHeight = data["metrics"]["lineHeight"];
	float ascender = data["metrics"]["ascender"];
	float descender = data["metrics"]["descender"];

	outFont.myLineHeight = lineHeight;
	outFont.myAscender = ascender;
	outFont.myDescender = descender;

	for (const auto& glyph : data["glyphs"])
	{
		Font::Glyph g;
		g.Unicode = glyph["unicode"];
		g.Advance = glyph["advance"];

		if (glyph.contains("planeBounds"))
		{
			g.PlaneBounds.Left = glyph["planeBounds"]["left"];
			g.PlaneBounds.Top = glyph["planeBounds"]["top"];
			g.PlaneBounds.Bottom = glyph["planeBounds"]["bottom"];
			g.PlaneBounds.Right = glyph["planeBounds"]["right"];
			g.AtlasBounds.Left = glyph["atlasBounds"]["left"];
			g.AtlasBounds.Top = glyph["atlasBounds"]["top"];
			g.AtlasBounds.Bottom = glyph["atlasBounds"]["bottom"];
			g.AtlasBounds.Right = glyph["atlasBounds"]["right"];

			g.AtlasBounds.Left /= floatWidth;
			g.AtlasBounds.Bottom /= floatHeight;
			g.AtlasBounds.Right /= floatWidth;
			g.AtlasBounds.Top /= floatHeight;
		}

		outFont.myGlyphs.emplace(static_cast<char>(g.Unicode), std::move(g));
	}

	return LoadTextureFromFile(aFontAtlas, outFont.myAtlas);
}
