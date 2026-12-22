#include <Engine.pch.h>

#include "ModelLoader.h"

#include <cassert>
#include <Logger.h>
#include <vector>
#include <CommonUtilities/RandomUtil.h>
#include <Config/Config.h>
#include <FileWatcher/FileWatcher.h>
#include <ThirdParty/TGAFBX/TGAFbx.h>

#include "Renderer/RHI/Objects/Vertex.h"
using namespace CommonUtilities;
#undef min
#undef max

static constexpr float METER_TO_UNIT_SIZE = 100.f;

ModelLoader::ModelLoader()
{
	TGA::FBX::Importer::InitImporter();
}


ModelLoader::~ModelLoader()
{
   TGA::FBX::Importer::UninitImporter();
}


ModelLoader& ModelLoader::Get()
{
    static ModelLoader instance;
    return instance;
}

bool ModelLoader::LoadFromFileInternal(const std::filesystem::path& aPath, Mesh& outMesh)
{
	using namespace CommonUtilities;
	std::string aName = aPath.stem().string();
	TGA::FBX::Mesh fbxMesh;
	TGA::FBX::FbxImportStatus result = TGA::FBX::Importer::LoadMesh(aPath, fbxMesh);
	bool success = false;
	if (result.Result == TGA::FBX::FbxImportResult::Success || result.Result == TGA::FBX::FbxImportResult::SuccessWithWarnings)
	{
		const std::string message = std::format("Loaded {} ", aPath.generic_string());
		LOG(message.c_str());
		//do translate that mesh to my mesh
		std::vector<Mesh::Element> elementList;
		std::vector<Vertex> vertexList;
		std::vector<unsigned> indexList;
		unsigned vertexOffset = 0;
		unsigned indexOffset = 0;
		//int count = 0;
		for (const auto& tgaElement : fbxMesh.Elements)
		{
			Mesh::Element element;
			element.materialIndex = tgaElement.MaterialIndex;
			element.vertexOffset = vertexOffset;
			element.vertexCount = static_cast<unsigned>(tgaElement.Vertices.size());

			element.indexOffset = indexOffset;
			element.indexCount = static_cast<unsigned>(tgaElement.Indices.size());

			elementList.push_back(element);


			//LOG(MFLog, Log, "Element: {}", count);
			//if (count)
			//{
			//	//break;
			//}
			//count++;

			for (const TGA::FBX::Vertex& tgaVertex : tgaElement.Vertices)
			{
				Vertex vertex;

				vertex.position = Vector4f(tgaVertex.Position);

				Vector4f color0 = Vector4f(tgaVertex.VertexColors[0]);
				vertex.color = color0;
				//float r = Random::GetRandomValue();
				//float g = Random::GetRandomValue();
				//float b = Random::GetRandomValue();

				//vertex.color = Vector4f(r, g, b, 1.f);
				
				vertex.boneIDs = tgaVertex.BoneIDs;
				vertex.boneWeights = tgaVertex.BoneWeights;
				vertex.normal = tgaVertex.Normal;
				vertex.tangent = tgaVertex.Tangent;
				vertex.uv0 = Vector2f(tgaVertex.UVs[0]);
				vertex.uv1 = Vector2f(tgaVertex.UVs[1]);
				//other stuff - randomize colors for the testing?

				vertexList.push_back(vertex);
			}


			for (const unsigned& tgaIndex : tgaElement.Indices)
			{
				indexList.push_back(tgaIndex + vertexOffset);
			}


			vertexOffset += element.vertexCount;
			indexOffset += element.indexCount;

		}


		Mesh::Skeleton skel;
		skel.boneNameToIndex = fbxMesh.Skeleton.BoneNameToIndex;

		for (const auto& tgaBone : fbxMesh.Skeleton.Bones)
		{
			Mesh::Skeleton::Bone bone;
			memcpy_s(&bone.bindPoseInverse, sizeof(Matrix4f), &tgaBone.BindPoseInverse, sizeof(float) * 16);
			bone.bindPoseInverse = bone.bindPoseInverse.GetTranspose();
			bone.name = tgaBone.Name;
			bone.parentIndex = tgaBone.ParentIdx;
			bone.children = tgaBone.Children;
			skel.bones.push_back(bone);
		}


		Vector4f boundingSphere = Vector4f(fbxMesh.BoxSphereBounds.Center[0], fbxMesh.BoxSphereBounds.Center[1], fbxMesh.BoxSphereBounds.Center[2], fbxMesh.BoxSphereBounds.Radius);

		LOG("MeshLoader - Bounding spher radius {}", boundingSphere.w);

		Vector3f min(FLT_MAX);
		Vector3f max(-FLT_MAX);
		for (size_t i = 0; i < vertexList.size(); i++)
		{
			min.x = Mathf::Min(min.x, vertexList[i].position.x);
			min.y = Mathf::Min(min.y, vertexList[i].position.y);
			min.z = Mathf::Min(min.z, vertexList[i].position.z);
			max.x = Mathf::Max(max.x, vertexList[i].position.x);
			max.y = Mathf::Max(max.y, vertexList[i].position.y);
			max.z = Mathf::Max(max.z, vertexList[i].position.z);
		}

		Vector3f center = (min + max) * 0.5f;
		float radius = (max - center).Length();
		boundingSphere = Vector4f(center.x, center.y, center.z, radius);


		outMesh.Init(aName, std::move(elementList), std::move(vertexList), std::move(indexList), boundingSphere);
		outMesh.SetSkeleton(std::move(skel));
		success = true;
	}
	else if (result.Result == TGA::FBX::FbxImportResult::FileNotFound)
	{
		const std::string message = std::format("MeshLoader - File Not Found {}", aPath.generic_string());
		LOG(message.c_str());
	}
	else
	{
		const std::string message = std::format("MeshLoader - Error {}", aPath.generic_string());
		LOG(message);
	}

	return success;
}

bool ModelLoader::LoadAnimationInternal(const std::filesystem::path& aPath, Animation& outAnimation)
{
	using namespace CommonUtilities;
	//TGA::FBX::Importer::InitImporter();
	TGA::FBX::Animation fbxAnim;
	TGA::FBX::FbxImportStatus result = TGA::FBX::Importer::LoadAnimation(aPath, fbxAnim);
	//bool success = false;
	if (result.Result == TGA::FBX::FbxImportResult::Success || result.Result == TGA::FBX::FbxImportResult::SuccessWithWarnings)
	{
		outAnimation.duration = static_cast<float>(fbxAnim.Duration);
		outAnimation.framesPerSecond = static_cast<float>(fbxAnim.FramesPerSecond);


		for (const auto& fbxFrame : fbxAnim.Frames)
		{
			Animation::Frame frame;
			for (const auto& fbxTransform : fbxFrame.LocalTransforms)
			{
				Matrix4f transform;
				memcpy_s(&transform, sizeof(Matrix4f), &fbxTransform.second, sizeof(float) * 16);
				frame.transforms[fbxTransform.first] = transform; //transpose? NOT!
			}
			outAnimation.frames.push_back(frame);
		}

		//fbxAnim.
		//LOG("Success - LoadAnimation");
		return true;
	}
	else
	{
		LOG("Error - LoadAnimation");
	}
	return false;
}

bool ModelLoader::LoadFromFile(const std::filesystem::path& aPath, std::shared_ptr<Mesh>& outMesh)
{
	std::filesystem::path meshPath = Config::ResolveDataPath(aPath);

	if (!outMesh)
	{
		LOG("outMesh was null for: {} - LoadFromFile is doing make_shared", aPath.generic_string());
		outMesh = std::make_shared<Mesh>();
	}

	//begin file watch
	std::weak_ptr<Mesh> weakMeshPtr = outMesh;
	assert(!weakMeshPtr.expired());
	FileWatcher::Get().AddFile(meshPath.string(), [this, weakMeshPtr](const std::string s, FileEventType t)
		{

			if (t != FileEventType::Changed)
			{
				LOG("ModelLoader FileWatcher callback {}", s);
			}

			if (!weakMeshPtr.expired())
			{
				Mesh& mesh = *weakMeshPtr.lock();
				LoadFromFileInternal(s, mesh);
				//LOG("Reloading {}", s);
			}
			else
			{
				LOG("Reloading asses requested but no one owns it so we dont load it! asset: {}", s);
			}
		});

	//end file whatch

	return LoadFromFileInternal(meshPath, *outMesh);
}

bool ModelLoader::LoadAnimationFromFile(const std::filesystem::path& aPath, std::shared_ptr<Animation>& outAnimation)
{
    if (myAnimationCache.contains(aPath))
    {
        *outAnimation = myAnimationCache[aPath];
        return true;
    }

	std::filesystem::path path = Config::ResolveDataPath(aPath);
	bool result = LoadAnimationInternal(path, *outAnimation);

    myAnimationCache[aPath] = *outAnimation;

	//we can save a weak ptr and return that if exists otherwise load again... 


	return result;
}

bool ModelLoader::LoadCube(Mesh& outMesh)
{
	using namespace CommonUtilities;
	float halfSize = .5f * METER_TO_UNIT_SIZE;
	Vector4f p0 = { -halfSize, -halfSize, -halfSize, 1 };
	Vector4f p1 = { -halfSize,  halfSize, -halfSize, 1 };
	Vector4f p2 = { halfSize,  halfSize, -halfSize, 1 };
	Vector4f p3 = { halfSize, -halfSize, -halfSize, 1 };
	Vector4f p4 = { -halfSize, -halfSize,  halfSize, 1 };
	Vector4f p5 = { -halfSize,  halfSize,  halfSize, 1 };
	Vector4f p6 = { halfSize,  halfSize,  halfSize, 1 };
	Vector4f p7 = { halfSize, -halfSize,  halfSize, 1 };
	//Vector4f color = {  1, 1,  1, 1};

	std::vector<Vertex> verticies = {
		{.position = p0, .color = {  0, 0,  1, 1},.normal = {0,0,-1}, .tangent = { 0,-1,  0}, .uv0 = {0,0} },	 //0	- front
		{.position = p1, .color = {  1, 0,  0, 1},.normal = {0,0,-1}, .tangent = { 0,-1,  0}, .uv0 = {0,1} },	 //1
		{.position = p2, .color = {  0, 1,  0, 1},.normal = {0,0,-1}, .tangent = { 0,-1,  0}, .uv0 = {1,1} },	 //2
		{.position = p3, .color = {  0, 0,  1, 1},.normal = {0,0,-1}, .tangent = { 0,-1,  0}, .uv0 = {1,0} },	 //3
		{.position = p4, .color = {  1, 0,  0, 1},.normal = {0,0,1},  .tangent = { 0, 1,  0}, .uv0 = {0,0} },	 //4	- back
		{.position = p5, .color = {  1, 0,  0, 1},.normal = {0,0,1},  .tangent = { 0, 1,  0}, .uv0 = {0,1} },	 //5
		{.position = p6, .color = {  1, 0,  0, 1},.normal = {0,0,1},  .tangent = { 0, 1,  0}, .uv0 = {1,1} },	 //6
		{.position = p7, .color = {  0, 0,  1, 1},.normal = {0,0,1},  .tangent = { 0, 1,  0}, .uv0 = {1,0} },	 //7
		{.position = p0, .color = {  1, 0,  0, 1},.normal = {0,-1,0}, .tangent = { 0, 0, -1}, .uv0 = {0,0} },	 //8	- bottom
		{.position = p3, .color = {  0, 0,  1, 1},.normal = {0,-1,0}, .tangent = { 0, 0, -1}, .uv0 = {0,1} },	 //9   
		{.position = p7, .color = {  0, 1,  0, 1},.normal = {0,-1,0}, .tangent = { 0, 0, -1}, .uv0 = {1,1} },	 //10
		{.position = p4, .color = {  1, 1,  0, 1},.normal = {0,-1,0}, .tangent = { 0, 0, -1}, .uv0 = {1,0} },	 //11
		{.position = p2, .color = {  1, 1,  0, 1},.normal = {0,1,0},  .tangent = { 0, 0,  1}, .uv0 = {0,0} },	 //13	- top
		{.position = p1, .color = {  1, 0,  1, 1},.normal = {0,1,0},  .tangent = { 0, 0,  1}, .uv0 = {0,1} },	 //12	
		{.position = p5, .color = {  1, 0,  1, 1},.normal = {0,1,0},  .tangent = { 0, 0,  1}, .uv0 = {1,1} },	 //15
		{.position = p6, .color = {  1, 0,  1, 1},.normal = {0,1,0},  .tangent = { 0, 0,  1}, .uv0 = {1,0} },	 //14
		{.position = p3, .color = {  1, 0,  1, 1},.normal = {1,0,0},  .tangent = {0,   1,  0}, .uv0 = {0,0} },	 //16	- right
		{.position = p2, .color = {  0, 1,  0, 1},.normal = {1,0,0},  .tangent = {0,   1,  0}, .uv0 = {0,1} },	 //17
		{.position = p6, .color = {  1, 1,  1, 1},.normal = {1,0,0},  .tangent = {0,   1,  0}, .uv0 = {1,1} },	 //18
		{.position = p7, .color = {  1, 1,  1, 1},.normal = {1,0,0},  .tangent = {0,   1,  0}, .uv0 = {1,0} },	 //19	
		{.position = p4, .color = {  1, 1,  1, 1},.normal = {-1,0,0}, .tangent = {0,  -1,  0}, .uv0 = {0,0} },	 //20	- left
		{.position = p5, .color = {  1, 1,  1, 1},.normal = {-1,0,0}, .tangent = {0,  -1,  0}, .uv0 = {0,1} },	 //21
		{.position = p1, .color = {  1, 0,  0, 1},.normal = {-1,0,0}, .tangent = {0,  -1,  0}, .uv0 = {1,1} },	 //22
		{.position = p0, .color = {  0, 0,  1, 1},.normal = {-1,0,0}, .tangent = {0,  -1,  0}, .uv0 = {1,0} },	 //23
	};

	std::vector<unsigned> indices = {
		0,1,2,		3,0,2,
		4,7,5,		6,5,7,
		8,9,10,		11,8,10,
		12,13,14,	15,12,14, //wrong diagonal?
		16,17,18,	19,16,18,
		20,21,22,	23,20,22
	};

	Mesh::Element cubeElement{};
	cubeElement.indexCount = static_cast<unsigned>(indices.size());
	cubeElement.vertexCount = static_cast<unsigned>(verticies.size());
	cubeElement.materialIndex = 0;
	const std::string name = "DefaultCube";


	Vector4f boundingSphere = Vector4f(0, 0, 0, halfSize * std::sqrt(3.f));

	outMesh.Init(name, { cubeElement }, std::move(verticies), std::move(indices), boundingSphere);
	return true;
}

bool ModelLoader::LoadPlane(Mesh& outMesh)
{

	/*

	//Layout; x is right, z is up, y is towards you

	1----2
	|  / | ---> x
	| /  |
	0----3
      |   \
	  v    ...

	*/
	using namespace CommonUtilities;
	float size = 10.0f * METER_TO_UNIT_SIZE;
	int N = 10; // NxN
	float step = size / static_cast<float>(N);
	float invSize = 1.f / size;
	std::vector<Vertex> verticies;

	Vector4f offset = { size*.5f ,0, size *.5f, 0 };

	for (int z = 0; z <= N; z++)
	{
		for (int x = 0; x <= N; x++)
		{
			/*int i = x + z * N;
			verts[i] = */
			Vector4f p = { x * step ,0, z * step, 1 };
			Vector2f uv = Vector2f{p.x * invSize, p.z * invSize } ;
			Vertex v;
			v.position = p - offset;
			v.uv0 = uv;
			v.color = uv.ToXY0().ToXYZ1();
			v.normal = Vector3f::up;
			v.tangent = Vector3f::right;
			verticies.push_back(v);
		}
	}

	std::vector<unsigned> indices;
	int index = 0;
	for (int z = 0; z < N; z++)
	{
		for (int x = 0; x < N; x++)
		{
			//int index = x + z * N;
			indices.push_back(index);
			indices.push_back(index + N + 1);
			indices.push_back(index + 1);

			indices.push_back(index + N + 1);
			indices.push_back(index + N + 2);
			indices.push_back(index + 1);
			index++;
		}
		index++;
	}



	Mesh::Element element{};
	element.indexCount = static_cast<unsigned>(indices.size());
	element.vertexCount = static_cast<unsigned>(verticies.size());
	element.materialIndex = 0;
	const std::string name = "DefaultPlane";

	Vector4f boundingSphere = Vector4f(0, 0, 0, size * .5f * std::sqrt(2.f));

	outMesh.Init(name, { element }, std::move(verticies), std::move(indices), boundingSphere);
	return true;
}


bool ModelLoader::LoadQuad(Mesh& outMesh)
{
	using namespace CommonUtilities;
	float halfSize = 0.5f * METER_TO_UNIT_SIZE;
	Vector4f p0 = { -halfSize,-halfSize,  0, 1 };
	Vector4f p1 = {  halfSize,-halfSize,  0, 1 };
	Vector4f p2 = {  halfSize, halfSize,  0, 1 };
	Vector4f p3 = { -halfSize, halfSize,  0, 1 };


	std::vector<Vertex> verticies = {
		{.position = p0, .color = {  0, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,0}, .uv1 = {0,0} },	 //0	- front
		{.position = p1, .color = {  0, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,0}, .uv1 = {0,1} },	 //1
		{.position = p2, .color = {  1, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,1}, .uv1 = {1,1} },	 //2
		{.position = p3, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },	 //3
	};


	/*
	
	//Layout; x is right, y is up, z is towards you
	//CCW winding

	1----2
	|  / |
	| /  |
	0----3

	*/

	std::vector<unsigned> indices = {
		0,2,1,		0,3,2
	};

	Mesh::Element element{};
	element.indexCount = static_cast<unsigned>(indices.size());
	element.vertexCount = static_cast<unsigned>(verticies.size());
	element.materialIndex = 0;
	const std::string name = "DefaultQuad";

	Vector4f boundingSphere = Vector4f(0, 0, 0, halfSize * std::sqrt(2.f));

	outMesh.Init(name, { element }, std::move(verticies), std::move(indices), boundingSphere);
	return true;
}

bool ModelLoader::LoadSphere(Mesh& outMesh)
{
	std::vector<Vertex> verticies;
	std::vector<unsigned> indicies;

	int steps = 16;
	float theta = 0;
	float phi = 0;

	float thetaStep = Mathf::Pi / static_cast<float>(steps);
	float phiStep = Mathf::Pi / static_cast<float>(steps);
	Vertex v;
	v.color = { 1,1,1,1 };
	

	//in my brain these two loops makes senss... but clearly there is somth wrong, either in vertx creation or triangulation...
	//but I cannot make sens of it right now;
	for (int iy = 0; iy <= steps; iy++)
	{

		for (int ix = 0; ix <= steps*2; ix++)
		{
			float x = Mathf::Sin(theta) * Mathf::Cos(phi);
			float y = Mathf::Cos(theta);
			float z = Mathf::Sin(theta) * Mathf::Sin(phi);
			v.position = { x,y,z,1 };
			v.position *= 100.f; //because cm... -.- :( *sad SI noises*
			v.position.w = 1.0f;
			v.normal = { x,y,z };

			float tx = Mathf::Sin(phi);
			float ty = 0;
			float tz = Mathf::Cos(phi);
			v.tangent = { tx,ty,tz };
			v.uv0.x = static_cast<float>(ix) / static_cast<float>(steps * 2);
			v.uv0.y = static_cast<float>(iy) / static_cast<float>(steps );
			v.uv1 = v.uv0;

			verticies.push_back(v);

			phi += phiStep;
		}
		theta += thetaStep;
	}

	int c = 0;
	int offset = steps * 2;
	for (int iy = 0; iy <= steps; iy++)
	{

		for (int ix = 0; ix < offset; ix++)
		{
			int i = c++;
			indicies.push_back(i + 1);
			indicies.push_back(i + offset);
			indicies.push_back(i);

			indicies.push_back(i + 1);
			indicies.push_back(i + offset + 1);
			indicies.push_back(i + offset);
			
		}
		int e = c-1;
		indicies.push_back(e);
		indicies.push_back(e - offset + 1);
		indicies.push_back(e + 1);

		indicies.push_back(e - offset + 1);
		indicies.push_back(e );
		indicies.push_back(e - offset); //udda
	
	}

	Mesh::Element element{};
	element.indexCount = static_cast<unsigned>(indicies.size());
	element.vertexCount = static_cast<unsigned>(verticies.size());
	element.materialIndex = 0;
	const std::string name = "DefaultSphere";

	Vector4f boundingSphere = Vector4f(0, 0, 0, 100.f);

	outMesh.Init(name, { element }, std::move(verticies), std::move(indicies), boundingSphere);

	return true;
}


bool ModelLoader::LoadBoid(Mesh& outMesh)
{
	using namespace CommonUtilities;
	float halfSize = METER_TO_UNIT_SIZE;
	Vector4f p0 = { 0,  .0f,  1, 1 };
	Vector4f p1 = { 0,  .2f,  0, 1 };
	Vector4f p2 = { 0, -.2f,  0, 1 };
	Vector4f p3 = { .5f, 0,  -.3f, 1 };
	Vector4f p4 = { -.5f, 0,  -.3f, 1 };


	std::vector<Vertex> verticies = {
		{.position = p0, .color = {  0, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,0}, .uv1 = {0,0} },
		{.position = p3, .color = {  1, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,1}, .uv1 = {1,1} },
		{.position = p1, .color = {  0, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,0}, .uv1 = {0,1} },

		{.position = p0, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },
		{.position = p1, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },
		{.position = p4, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },

		{.position = p0, .color = {  0, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,0}, .uv1 = {0,0} },
		{.position = p2, .color = {  0, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,0}, .uv1 = {0,1} },
		{.position = p3, .color = {  1, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,1}, .uv1 = {1,1} },

		{.position = p0, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },
		{.position = p4, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },
		{.position = p2, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },

		{.position = p1, .color = {  0, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,0}, .uv1 = {0,0} },
		{.position = p3, .color = {  0, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,0}, .uv1 = {0,1} },
		{.position = p2, .color = {  1, 1,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {1,1}, .uv1 = {1,1} },

		{.position = p1, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },
		{.position = p2, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },
		{.position = p4, .color = {  1, 0,  0, 1},.normal = {0,0, 1}, .tangent = { 0,-1,  0}, .uv0 = {0,1}, .uv1 = {1,0} },

	};



	std::vector<unsigned> indices = {
		0,1,2,		3,4,5,
		6,7,8,		9,10,11,
		12,13,14,	15,16,17
	};

	for (size_t i = 0; i < indices.size(); i += 3)
	{

		Vector3f pp0 = verticies[i + 0].position.ToXYZ();
		Vector3f pp1 = verticies[i + 1].position.ToXYZ();
		Vector3f pp2 = verticies[i + 2].position.ToXYZ();

		verticies[i + 0].position = (pp0 * halfSize).ToXYZ1();
		verticies[i + 1].position = (pp1 * halfSize).ToXYZ1();
		verticies[i + 2].position = (pp2 * halfSize).ToXYZ1();


		Vector3f d1 = pp1 - pp0;
		Vector3f d2 = pp2 - pp0;
		Vector3f n = d1.Cross(d2).GetNormalized();
		verticies[i + 0].normal = n;
		verticies[i + 1].normal = n;
		verticies[i + 2].normal = n;
		verticies[i + 0].tangent = n.Cross(d1).GetNormalized();
		verticies[i + 1].tangent = n.Cross(d1).GetNormalized();
		verticies[i + 2].tangent = n.Cross(d1).GetNormalized();
		//shadows wont work if uvs are scuffed, I think...
	}


	Mesh::Element element{};
	element.indexCount = static_cast<unsigned>(indices.size());
	element.vertexCount = static_cast<unsigned>(verticies.size());
	element.materialIndex = 0;
	const std::string name = "DefaultBoid";

	Vector4f boundingSphere = Vector4f(0, 0, 0, halfSize); //compute a tighter one...

	outMesh.Init(name, { element }, std::move(verticies), std::move(indices), boundingSphere);
	return true;
}