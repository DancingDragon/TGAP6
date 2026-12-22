#include <Engine.pch.h>
#include "AssetLibrary.h"
//AssetLibrary& AssetLibrary::Get()
//{
//	static AssetLibrary instance;
//	return instance;
//}



AssetLibrary::AssetLibrary()
{
	TGA::FBX::Importer::InitImporter();
    //Default Mesh
	myDefaultAsset<Mesh> = std::make_shared<Mesh>();
	ModelLoader::Get().LoadCube(*myDefaultAsset<Mesh>);

    //Default Texture
    myDefaultAsset<Texture> = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/DebugTextures/T_MissingTexture_C.dds");

    //Default Cube Map
    myDefaultCubeMap = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Shipyard.dds");
   
    
    //Default Material
    myDefaultAsset<Material> = std::make_shared<Material>();
    MaterialDescription matDesc;
    matDesc.name = "Basic Material";
    matDesc.domain = MaterialDomain::Surface;
    matDesc.shadingModel = ShadingModel::Lit;
    matDesc.blendMode = BlendMode::Opaque;
    matDesc.materialShaderCode = "Textured.hlsli";
    Engine::renderer->CreateMaterial(matDesc, *myDefaultAsset<Material>);
    
    std::shared_ptr<Texture> texMissing = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/DebugTextures/T_MissingTexture_C.dds");
    std::shared_ptr<Texture> texMissingN = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/DebugTextures/T_MissingTexture_N.dds");
    std::shared_ptr<Texture> texMissingM = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/DebugTextures/T_MissingTexture_M.dds");
    myDefaultAsset<Material>->SetTexture(0, texMissing);
    myDefaultAsset<Material>->SetTexture(1, texMissingN);
    myDefaultAsset<Material>->SetTexture(2, texMissingM);

    //DEFUALT CUBE
	auto dc = std::make_shared<Mesh>();
	ModelLoader::Get().LoadCube(*dc);
    myPermanentMeshses.push_back(dc);
    myAssets<Mesh>["basicshapes\\cube.fbx"] = dc;

    //DEFAULT PLANE
    auto dp = std::make_shared<Mesh>();
    ModelLoader::Get().LoadPlane(*dp);
    myPermanentMeshses.push_back(dp);
    myAssets<Mesh>["basicshapes\\plane.fbx"] = dp;
}

AssetLibrary::~AssetLibrary()
= default;


std::shared_ptr<Texture> AssetLibrary::GetDefaultCubeMap()
{
    return myDefaultCubeMap;
}

void AssetLibrary::ClearUnusedAssets()
{
    myStoredAssets.erase(std::remove_if(myStoredAssets.begin(), myStoredAssets.end(),
        [](const std::shared_ptr<void>& asset)
        {
            return asset.use_count() <= 1;
        }),
        myStoredAssets.end()
    );
}

bool AssetLibrary::CreateMaterial(const MaterialDescription& aDescription)
{
    std::shared_ptr<Material> mat = std::make_shared<Material>();
    if (!Engine::renderer->CreateMaterial(aDescription, *mat))
        return false;

    std::string lowername = aDescription.name;
    std::ranges::transform(lowername, lowername.begin(), tolower);

    std::weak_ptr<Material> weakMat = mat;
    myAssets<Material>[lowername] = weakMat;


    //LOAD PARAMS 


    myStoredAssets.push_back(mat);
	
    //ASSIGNING DEFAULT TEXTURES
	{
		std::shared_ptr<Texture> defaultAlbedo = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/T_MissingTexture_C.dds");
		std::shared_ptr<Texture> defaultNormalMap = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/T_MissingTexture_N.dds");
		std::shared_ptr<Texture> defaultMaterialMap = Engine::assetLibrary->GetAsset<Texture>("Environment/Common/Material/T_MissingTexture_M.dds");
        mat->SetTexture(0, defaultAlbedo);
        mat->SetTexture(1, defaultNormalMap);
        mat->SetTexture(2, defaultMaterialMap);
	}

    std::shared_ptr<MaterialDescription> shared_desc = std::make_shared<MaterialDescription>(aDescription);
    std::weak_ptr<MaterialDescription> weak_desc = shared_desc;

    myAssets<MaterialDescription>[lowername] = weak_desc;
    myStoredAssets.push_back(shared_desc);
    return true;
}
