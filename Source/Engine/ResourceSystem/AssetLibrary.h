#pragma once
#include <memory>
#include "ModelLoader.h"
#include <ThirdParty/TGAFBX/TGAFbx.h>
#include <Engine.h>
#include <Logger.h>
#include <Config/Config.h>
#include <Renderer/UI/UILoader.h>


class Renderer;
class Texture;
class Mesh;
class NavMesh;

class AssetLibrary
{
public:
	
	template <typename T>
	std::shared_ptr<T> GetAsset(const std::filesystem::path& aPath);
    
    template <typename T>
    bool HasAsset(const std::string& aPath);

    template <typename T>
    void StoreAsset(const std::string& aPath, std::shared_ptr<T>& asset);

    template <typename T>
    std::shared_ptr<T> GetDefaultAsset();

    std::shared_ptr<Texture> GetDefaultCubeMap();

    template <typename T>
    void ReloadAssets();

    void ClearUnusedAssets();

    bool CreateMaterial(const MaterialDescription& aDescription);

    AssetLibrary();
    ~AssetLibrary();
private:

    template <typename T>
    bool LoadAsset(const std::filesystem::path& aPath, std::shared_ptr<T>& outAsset);

    template <typename T>
    inline static std::unordered_map<std::string, std::weak_ptr<T>> myAssets;
    template <typename T>
    inline static std::shared_ptr<T> myDefaultAsset;
    inline static std::shared_ptr<Texture> myDefaultCubeMap;

    inline static std::vector<std::shared_ptr<void>> myStoredAssets;

    std::vector<std::shared_ptr<Mesh>> myPermanentMeshses;
};

#include "AssetLibrary.inl"