#include <FileWatcher/FileWatcher.h>
#include "AssetLibrary.h"
#include <ThirdParty/nlohmann/nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <Renderer/Renderer.h>
#include <ResourceSystem/AssetExporter.h>
#include <Misc/JsonHelpers.h>

#undef min
#undef max
template <typename T>
inline std::shared_ptr<T> AssetLibrary::GetAsset(const std::filesystem::path& aPath)
{
	std::string lowerPath(aPath.string());
	std::ranges::transform(lowerPath, lowerPath.begin(), tolower);

	bool existed = myAssets<T>.contains(lowerPath);

	std::weak_ptr<T>& storedAsset = myAssets<T>[lowerPath];
	if (storedAsset.expired())
	{
		std::shared_ptr<T> asset = std::make_shared<T>();
		if (!LoadAsset<T>(Config::ResolveDataPath(aPath), asset))
		{
			Logger::Log(LogVerbosity::Error, "{} not found on path: {}, loading default", typeid(T).name(), aPath.string());
			asset = myDefaultAsset<T>;
		}
		if (!existed)
		{
#pragma region begin file watch
			if constexpr (std::is_same<T, Material>::value)
			{
				//Related shaders are watched in loadasset
				std::weak_ptr<T> weakPtr = asset;
				assert(!weakPtr.expired());
				std::string actualMaterialPath = Config::ResolveDataPath("Materials/" + lowerPath + ".json").string();
				FileWatcher::Get().AddFile(actualMaterialPath, [this, weakPtr](const std::string s, FileEventType t)
					{
						if (t != FileEventType::Changed)
						{
							LOG("FileWatcher callback {}", s);
						}

						if (!weakPtr.expired())
						{
							std::shared_ptr<T> asset = weakPtr.lock();
							LoadAsset<T>(std::filesystem::path(s).filename(), asset);
							//LOG("Reloading {}", s);
						}
						else
						{
							LOG("Reloading assets requested but no one owns it so we dont load it(we should not be watching this file...)! asset: {}", s);
						}
					});
			}
			else
			{
				std::weak_ptr<T> weakPtr = asset;
				assert(!weakPtr.expired());
				FileWatcher::Get().AddFile(Config::ResolveDataPath(lowerPath).string(), [this, weakPtr](const std::string s, FileEventType t)
					{
						if (t != FileEventType::Changed)
						{
							LOG("FileWatcher callback {}", s);
						}

						if (!weakPtr.expired())
						{
							std::shared_ptr<T> asset = weakPtr.lock();
							LoadAsset<T>(std::filesystem::path(s), asset);
							//LOG("Reloading {}", s);
						}
						else
						{
							LOG("Reloading assets requested but no one owns it so we dont load it(we should not be watching this file...)! asset: {}", s);
						}
					});
			}
#pragma endregion
		}
		myStoredAssets.push_back(asset);
		myAssets<T>[lowerPath] = asset;
		return asset;
	}
	return storedAsset.lock();
}
#include <iostream>
template <typename T>
inline bool AssetLibrary::HasAsset(const std::string& aPath)
{
	std::string lowerPath = aPath;
	std::ranges::transform(lowerPath, lowerPath.begin(), tolower);
	return myAssets<T>.contains(lowerPath) && !myAssets<T>[lowerPath].expired();
}

template <typename T>
inline void AssetLibrary::StoreAsset(const std::string& aPath, std::shared_ptr<T>& asset)
{
	std::string lowerPath = aPath;
	std::ranges::transform(lowerPath, lowerPath.begin(), tolower);
	myAssets<T>[lowerPath] = asset;
}


template<typename T>
inline std::shared_ptr<T> AssetLibrary::GetDefaultAsset()
{
	return myDefaultAsset<T>;
}

template<typename T>
inline void AssetLibrary::ReloadAssets()
{
	for (auto& [path, asset] : myAssets<T>)
	{
		if (!asset.expired())
		{
			std::shared_ptr<T> tempAsset = asset.lock();
			LoadAsset<T>(path, tempAsset);
		}
	}
}


template <>
inline bool AssetLibrary::LoadAsset(const std::filesystem::path& aPath, std::shared_ptr<Mesh>& outAsset)
{
	std::filesystem::path meshPath = aPath;
	meshPath.replace_extension(".mesh");
	FILE* file = nullptr;
	errno_t error = fopen_s(&file, meshPath.generic_string().c_str(), "rb+");
	if (!error)
	{
		Serializer serializer;
		serializer.filePtr = file;
		serializer.isReading = true;
		outAsset->Serialize(&serializer);
		fclose(file);
		return true;
	}
	else
	{
		LOG("{} not found... looking for fbx", meshPath.generic_string());
		meshPath.replace_extension(".fbx");
	}

	using namespace CommonUtilities;
	std::string aName = aPath.stem().string();
	TGA::FBX::Mesh fbxMesh;
	TGA::FBX::FbxImportStatus result = TGA::FBX::Importer::LoadMesh(meshPath, fbxMesh);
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

		//LOG("MeshLoader - Bounding spher radius {}", boundingSphere.w);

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


		outAsset->Init(aName, std::move(elementList), std::move(vertexList), std::move(indexList), boundingSphere);
		outAsset->SetSkeleton(std::move(skel));
		success = true;
	}
	else if (result.Result == TGA::FBX::FbxImportResult::FileNotFound)
	{
		const std::string message = std::format("MeshLoader - File Not Found, Path: {}", aPath.generic_string());
		Logger::Log(LogVerbosity::Error, message);
	}
	else
	{
		const std::string message = std::format("MeshLoader - Error, Path: {}", aPath.generic_string());
		Logger::Log(LogVerbosity::Error, message);
	}

	return success;
}


template <>
inline bool AssetLibrary::LoadAsset(const std::filesystem::path& aPath, std::shared_ptr<Animation>& outAsset)
{
	outAsset = std::make_shared<Animation>();


	std::filesystem::path path = aPath;
	path.replace_extension(".anim");
	FILE* file = nullptr;
	errno_t error = fopen_s(&file, path.generic_string().c_str(), "rb+");
	if (!error)
	{
		Serializer serializer;
		serializer.filePtr = file;
		serializer.isReading = true;
		sz::Serialize(&serializer, *outAsset);
		fclose(file);
		return true;
	}
	else
	{
		LOG("{} not found... looking for fbx", path.generic_string());
		path.replace_extension(".fbx");
	}



	using namespace CommonUtilities;
	TGA::FBX::Animation fbxAnim;
	TGA::FBX::FbxImportStatus result = TGA::FBX::Importer::LoadAnimation(path, fbxAnim);

	if (result.Result == TGA::FBX::FbxImportResult::Success || result.Result == TGA::FBX::FbxImportResult::SuccessWithWarnings)
	{
		outAsset->duration = static_cast<float>(fbxAnim.Duration);
		outAsset->framesPerSecond = static_cast<float>(fbxAnim.FramesPerSecond);


		for (const auto& fbxFrame : fbxAnim.Frames)
		{
			Animation::Frame frame;
			for (const auto& fbxTransform : fbxFrame.LocalTransforms)
			{
				Matrix4f transform;
				memcpy_s(&transform, sizeof(Matrix4f), &fbxTransform.second, sizeof(float) * 16);
				frame.transforms[fbxTransform.first] = transform; //transpose? NOT!
			}
			outAsset->frames.push_back(frame);
		}

		return true;
	}
	else
	{
		LOG("Error - LoadAnimation");
	}
	return false;
}

template <>
inline bool AssetLibrary::LoadAsset(const std::filesystem::path& aPath, std::shared_ptr<Texture>& outAsset)
{
	std::filesystem::path texturePath = aPath;
	bool result = Engine::renderer->LoadTextureFromFile(texturePath, *outAsset);
	if (!result) {
		//set default texture?
		return false;
	}
	return true;
}

template <>
inline bool AssetLibrary::LoadAsset<Font>(const std::filesystem::path& aPath, std::shared_ptr<Font>& outAsset)
{
	return UILoader::LoadFromAsset(aPath, outAsset);
}

template <>
inline bool AssetLibrary::LoadAsset(const std::filesystem::path& aPath, std::shared_ptr<Material>& outAsset)
{
	std::string lowername = aPath.filename().string();
	std::ranges::transform(lowername, lowername.begin(), tolower);
	bool succeed = false;
	if (auto findit = myAssets<MaterialDescription>.find(lowername); findit != myAssets<MaterialDescription>.end())
	{
		succeed = Engine::renderer->CreateMaterial(*(findit->second.lock()), *outAsset);
	}
	else
	{

		std::filesystem::path materialPath = "Materials" / aPath.filename();
		materialPath = Config::ResolveDataPath(materialPath);
		materialPath.replace_extension(".json");


		if (!std::filesystem::exists(materialPath))
			return false;
		std::ifstream file(materialPath, std::ios::in);
		assert(file);
		nlohmann::json jsonData;
		file >> jsonData;
		file.close();

		MaterialDescription matDesc;
		matDesc.name = jsonData["Name"].get<std::string>();
		matDesc.domain = static_cast<MaterialDomain>(jsonData["Domain"].get<int>());
		matDesc.shadingModel = static_cast<ShadingModel>(jsonData["Shading"].get<int>());
		matDesc.blendMode = static_cast<BlendMode>(jsonData["BlendMode"].get<int>());
		matDesc.cullMode = static_cast<CullMode>(jsonData.value<int>("CullMode", 2));
		matDesc.materialShaderCode = jsonData["MaterialShader"].get<std::string>();
		succeed = Engine::renderer->CreateMaterial(matDesc, *outAsset);
		for (const auto& param : jsonData["textures"])
		{
			const std::string name = param["name"].get<std::string>() + "Texture";
			const std::string path = param["path"].get<std::string>();
			std::shared_ptr<Texture> texture = GetAsset<Texture>(path);
			outAsset->SetTexture(name, texture);
		}
		for (const auto& param : jsonData["shaderParams"])
		{
			const std::string name = "MB_" + param["name"].get<std::string>();
			//const std::string path = param["path"].get<std::string>();
			const MaterialParameterInfo* matparam = outAsset->GetParameterByName(name);

			switch (matparam->type)
			{
			case MaterialParameterType::Float:
				outAsset->SetValue<float>(name, param["value"].get<float>());
				break;
			case MaterialParameterType::Float2:
			{
				CommonUtilities::Vector2f arr;
				CommonUtilities::from_json(param["value"], arr);
				outAsset->SetValue<CommonUtilities::Vector2f>(name, arr);
				break;
			}
			case MaterialParameterType::Float3:
			{
				CommonUtilities::Vector3f arr;
				CommonUtilities::from_json(param["value"], arr);
				outAsset->SetValue<CommonUtilities::Vector3f>(name, arr);
				break;
			}
			case MaterialParameterType::Float4:
			{
				CommonUtilities::Vector4f arr;
				CommonUtilities::from_json(param["value"], arr);
				outAsset->SetValue<CommonUtilities::Vector4f>(name, arr);
				break;
			}
			case MaterialParameterType::Int:
				outAsset->SetValue<int>(name, param["value"].get<int>());
				break;
			case MaterialParameterType::Int2:
			{
				CommonUtilities::Vector2i arr;
				CommonUtilities::from_json(param["value"], arr);
				outAsset->SetValue<CommonUtilities::Vector2i>(name, arr);
				break;
			}
			case MaterialParameterType::Int3:
			{
				CommonUtilities::Vector3i arr;
				CommonUtilities::from_json(param["value"], arr);
				outAsset->SetValue<CommonUtilities::Vector3i>(name, arr);
				break;
			}
			case MaterialParameterType::Int4:
			{
				CommonUtilities::Vector4i arr;
				CommonUtilities::from_json(param["value"], arr);
				outAsset->SetValue<CommonUtilities::Vector4i>(name, arr);
				break;
			}
			case MaterialParameterType::Bool:
				outAsset->SetValue<unsigned>(name, static_cast<unsigned>(param["value"].get<bool>()));
				break;
			}
		}
	}

	//Loading textures
	

	//load parameters here



	return succeed;

}

template <>
inline bool AssetLibrary::LoadAsset(const std::filesystem::path& aPath, std::shared_ptr<MaterialInstance>& outAsset)
{
	aPath;
	outAsset;
	return true;
}
