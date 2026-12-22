#pragma once
#include <filesystem>
#include <unordered_map>
#include <Renderer/RHI/Objects/Mesh.h>
#include <Scene/Animation/Animation.h>



class ModelLoader
{
public:
	static ModelLoader& Get();
	bool LoadFromFile(const std::filesystem::path& aPath, std::shared_ptr<Mesh>& outMesh);
	bool LoadAnimationFromFile(const std::filesystem::path& aPath, std::shared_ptr<Animation>& outAnimation);
	bool LoadCube(Mesh& outMesh);
	bool LoadPlane(Mesh& outMesh);
	bool LoadQuad(Mesh& outMesh);
	bool LoadSphere(Mesh& outMesh);
	bool LoadBoid(Mesh& outMesh);

	bool LoadFromFileInternal(const std::filesystem::path& aPath, Mesh& outMesh);
	bool LoadAnimationInternal(const std::filesystem::path& aPath, Animation& outAnimation);

private:

	ModelLoader();
	~ModelLoader();

    std::unordered_map<std::filesystem::path, Animation> myAnimationCache;
};

