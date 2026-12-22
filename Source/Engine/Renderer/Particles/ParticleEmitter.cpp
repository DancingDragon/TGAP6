#include "Engine.pch.h"
#include "ParticleEmitter.h"
#include <Engine.h>
#include <Logger.h>
#include <Renderer/Renderer.h>

using namespace CommonUtilities;
std::unordered_map<std::string, PipelineStateObject*> locPipelineStateObjects;

void ParticleEmitter::Update(float aDeltaTime)
{

	myLifetime += aDeltaTime;
	//if (myLifetime > description->totalLifetime)
	//{
	//	return;
	//}

	Vector3f min = { FLT_MAX };
	Vector3f max = { -FLT_MAX };
	for (size_t i = 0; i < particles.size(); i++)
	{
		UpdateParticle(aDeltaTime, particles[i], i);
		Vector3f pos = particles[i].position.ToXYZ();
		//Vector3f pos = transform.TransformPoint(particles[i].position.ToXYZ());
		min = Vector3f::Min(pos, min);
		max = Vector3f::Max(pos, max);
	}

	min -= {myBoundsExpand, myBoundsExpand, myBoundsExpand };
	max += {myBoundsExpand, myBoundsExpand, myBoundsExpand };

	bounds.InitWithMinAndMax(min, max);
}

void ParticleEmitter::Init(ParticleEmitterDescription* aDesc)
{
	assert(aDesc);
	description = aDesc;
	const int numParticles = Math<int>::Max(static_cast <int>(ceilf(description->spawnRate * description->particleLifetimeMax)), static_cast <int>(description->burstCount));
	particles.resize(numParticles);

	if (description->burstCount)
	{
		for (int i = 0; i < description->burstCount; i++)
		{
			InitParticle(particles[i], 0);
		}
	}

	for (int i = 0; i < numParticles - description->burstCount; i++)
	{
		InitParticle(particles[i], i);
	}
	myBoundsExpand = 0;
	for (auto keyValue: description->size.values)
	{
		myBoundsExpand = Mathf::Max(myBoundsExpand, keyValue.value.Length());
	}


	std::string pipelineId = description->vertexShaderPath + description->geometryShaderPath + description->geometryShaderPath; //ouch

	if (locPipelineStateObjects.contains(pipelineId))
	{
		pipeline = locPipelineStateObjects.at(pipelineId);
	}
	else
	{
		ShaderCompileDescription shaderDesc;
		shaderDesc.shaderRoot = Engine::renderer->GetShaderRoot();
		shaderDesc.compileDebug = ANY_DEBUG;
		Shader vertexShader;
		Shader pixelShader;
		Shader geometryShader;
		{
			shaderDesc.type = ShaderType::Vertex;
			shaderDesc.filePath = shaderDesc.shaderRoot / description->vertexShaderPath;
			Engine::renderer->GetRHI().CompileShader(shaderDesc, vertexShader);
		}
		{
			shaderDesc.type = ShaderType::Geometry;
			shaderDesc.filePath = shaderDesc.shaderRoot / description->geometryShaderPath;
			Engine::renderer->GetRHI().CompileShader(shaderDesc, geometryShader);
		}
		{
			shaderDesc.type = ShaderType::Pixel;
			shaderDesc.filePath = shaderDesc.shaderRoot / description->pixelShaderPath;
			Engine::renderer->GetRHI().CompileShader(shaderDesc, pixelShader);
		}
		PipelineStateDescription pDesc;
		pDesc.vertexShader.bytecode = vertexShader.GetDataPtr();
		pDesc.vertexShader.bytecodeSize = vertexShader.GetDataSize();
		pDesc.geometryShader.bytecode = geometryShader.GetDataPtr();
		pDesc.geometryShader.bytecodeSize = geometryShader.GetDataSize();
		pDesc.pixelShader.bytecode = pixelShader.GetDataPtr();
		pDesc.pixelShader.bytecodeSize = pixelShader.GetDataSize();
		pDesc.blendMode = BlendMode::Alpha;
		pDesc.name = "ParticleSystem";
		pDesc.inputLayoutElements = ParticleVertex::GetDescription();
		pDesc.topology = Topology::PointList;
		pDesc.depthStencilState = DepthStencilState::ReadOnly;
		pipeline = new PipelineStateObject();
		if (!Engine::renderer->GetRHI().CreatePipelineStateObject(pDesc, *pipeline))
		{
			LOG_WARN("ParticleEmitter CreatePipelineStateObject fail");
			pipeline = nullptr;
		}
		else
		{
			locPipelineStateObjects[pipelineId] = pipeline;
		}
	}


}

void ParticleEmitter::InitParticle(ParticleVertex& aParticle, size_t aIndex)
{
	aParticle.lifeTime = 0.0f;
	if (description->spawnRate)
	{
		const float spawnRateInv = 1.0f / description->spawnRate;
		aParticle.lifeTime -= static_cast<float>(aIndex) * spawnRateInv;
	}



	aParticle.totalLifeTime = Random::GetRandomRange(description->particleLifetimeMin, description->particleLifetimeMax);
	//aParticle.lifeTime = 0;

	//set other here
	float r = 100;
	float phi = Random::GetRandomRange(0, Mathf::Pi);
	float theta = Random::GetRandomRange(0, Mathf::TwoPi);
	float x = r * Mathf::Cos(theta) * Mathf::Sin(phi);
	float y = r * Mathf::Sin(theta) * Mathf::Sin(phi);
	float z = 0;// r* Mathf::Cos(phi);
	//description->velocity
	aParticle.velocity = { x,y,z };

	aParticle.velocity = Vector3f::up * 500.f;// -aParticle.velocity;

	////debug make smarter...
	//if (aParticle.velocity.Dot(Vector3f::up) < 0)
	//{
	//	aParticle.velocity = Vector3f::up*100.f;// -aParticle.velocity;
	//}

	aParticle.position = { x,0,y,1 };
	aParticle.angle = Random::GetRandomRange(0, Mathf::TwoPi);
	aParticle.color = description->color.Evaluate(0);

}

void ParticleEmitter::UpdateParticle(float aDeltaTime, ParticleVertex& aParticle, size_t aIndex)
{
	aParticle.lifeTime += aDeltaTime;

	if (aParticle.lifeTime < 0) return;

	if (aParticle.lifeTime >= aParticle.totalLifeTime )
	{
		InitParticle(aParticle, aIndex);
	}

	float t = aParticle.lifeTime / aParticle.totalLifeTime;

	aParticle.color = description->color.Evaluate(t);
	aParticle.size = description->size.Evaluate(t);
	//aParticle.size = { 100,100 };// description->size.Evaluate(t);
	aParticle.angle = description->angle.Evaluate(t);
	aParticle.velocity.y -= 982.f * description->gravityMultiplier * aDeltaTime;
	aParticle.position += aParticle.velocity.ToXYZ0() * aDeltaTime;

}


Matrix4f ParticleEmitter::GetObjectToWorld(const Matrix4f* aParent) const
{
	if (aParent)
	{
		return transform.GetModelToWorld() * (*aParent);
	}
	assert(false);
	return transform.GetModelToWorld();
}