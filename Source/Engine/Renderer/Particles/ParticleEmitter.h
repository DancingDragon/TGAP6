#pragma once
#include <string>
#include <Renderer/Materials/MaterialInterface.h>
#include <CommonUtilities/Curve.hpp>
#include <Renderer/RHI/PipelineStateObject.h>
#include <Renderer/RHI/Objects/Vertex.h>
#include <Transform.h>
#include <CommonUtilities/Matrix.hpp>
#include <CommonUtilities/AABB3D.hpp>

struct ParticleEmitterDescription
{
	std::string name;
	//Transform transform;
	CommonUtilities::Vector3f emitterSize = CommonUtilities::Vector3f::one;
	float spawnRate = 1.0f;
	Curve<CommonUtilities::Vector4f> color;
	Curve<CommonUtilities::Vector2f> size;
	CommonUtilities::Vector3f velocity = CommonUtilities::Vector3f::zero;
	int burstCount = 0;
	float gravityMultiplier = 0.0f;
	float totalLifetime = 5.0f;
	float particleLifetimeMin = 5.0f;
	float particleLifetimeMax = 5.0f;
	Curve<float> angle;
	CommonUtilities::Vector4f channelMask = { 1, 1, 1, 1 };
	std::unordered_map<unsigned, std::shared_ptr<Texture>> textures;
	std::string vertexShaderPath;
	std::string geometryShaderPath;
	std::string pixelShaderPath;
};

struct ParticleEmitter
{
	void Update(float aDeltaTime);
	
	//desc is not owned or copied so object must stay 
	void Init(ParticleEmitterDescription* aDesc);
	CommonUtilities::Matrix4f GetObjectToWorld(const CommonUtilities::Matrix4f* aParent) const;


	void InitParticle(ParticleVertex& aParticle, size_t aIndex);
	void UpdateParticle(float aDeltaTime, ParticleVertex& aParticle, size_t aIndex);

	Transform transform;
	std::vector<ParticleVertex> particles;
	ParticleEmitterDescription* description;
	PipelineStateObject* pipeline;
	Buffer vertexBuffer;
	CommonUtilities::AABB bounds;
private:
	float myBoundsExpand = 0;
	float myLifetime = 0;
};