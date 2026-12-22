#include <Engine.pch.h>
#include "Geometry.h"
#include "Engine/Engine.h"
#include <ResourceSystem/AssetLibrary.h>
#include <ResourceSystem/LevelImporter.h>
#include <Scene/Entity.h>
using namespace CommonUtilities;

//insane
const Matrix4f Geometry::IdentitySkeleton[128] = { Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity,Matrix4f::Identity };


Geometry::~Geometry()
{
	delete[] animationData;
	animationData = nullptr;
}

MaterialInterface* Geometry::GetMaterial(int aElementIndex)
{
    return materials[mesh->GetElementMaterialIndex(aElementIndex)].get();
}

void Geometry::AddMaterial(unsigned aSlot, const std::shared_ptr<MaterialInterface>& aMaterial)
{
	if (materials.size() <= aSlot)
	{
		materials.resize(static_cast<size_t>(aSlot) + 1);
	}
	materials[aSlot] = aMaterial;
}

bool Geometry::Load(const nlohmann::json& someData)
{
    std::filesystem::path meshPath = someData["ContentPath"].get<std::string>();
    meshPath = LevelImporter::RemoveGameFromPath(meshPath);
    

    meshPath.replace_extension(".fbx");

    mesh = Engine::assetLibrary->GetAsset<Mesh>(meshPath);
    if (!mesh)
        return false;
    //LOG("Mesh name:{}", mesh->GetName());
    transform = LevelImporter::UnrealToCommonUtilitiesMatrix(someData["Transform"]);

    std::shared_ptr<MaterialInstance> defMat = MaterialInstance::Create("Default material", Engine::assetLibrary->GetDefaultAsset<Material>());
    materials.resize(mesh->GetNumMaterialsSlots(), defMat); //nullptr
    unsigned slot = 0;
    for (const nlohmann::json& materialJson : someData["Materials"])
    {
        if (materialJson.empty()) 
        {
            AddMaterial(slot, Engine::assetLibrary->GetDefaultAsset<Material>());
            continue;
        }
        //do stuff with the materials
        std::shared_ptr<MaterialInstance> material;
        if (Engine::assetLibrary->HasAsset<MaterialInstance>(materialJson["Name"]))
        {
            AddMaterial(slot++, Engine::assetLibrary->GetAsset<MaterialInstance>(materialJson["Name"]));
            continue;
        }

        if (materialJson.contains("Parent"))
        {
            if (materialJson["Parent"] == "Self")
                material = MaterialInstance::Create(materialJson["Name"], Engine::assetLibrary->GetAsset<Material>(materialJson["Name"]));
            else 
                material = MaterialInstance::Create(materialJson["Name"], Engine::assetLibrary->GetAsset<Material>(materialJson["Parent"]));
        }
        else
            material = MaterialInstance::Create(materialJson["Name"], Engine::assetLibrary->GetAsset<Material>(materialJson["Name"]));

        for (const nlohmann::json& parameter : materialJson["Parameters"])
        {
            switch (parameter["Type"].get<int>())
            {
            case 0: // float
            {
                std::string valueName = "MB_" + parameter["Name"].get<std::string>();
                material->SetValue(valueName, parameter["Value"].get<float>());
                break;
            }
            case 1: // float4
            {
                std::string valueName = "MB_" + parameter["Name"].get<std::string>();
                float values[4];
                parameter["Value"].get_to(values);
                CommonUtilities::Vector4f actualvalues = values;
                material->SetValue(valueName, actualvalues);
                break;
            }

            case 3: // texture
            {
                std::filesystem::path texturePath = parameter["Value"]["Path"].get<std::string>();
                texturePath.replace_extension(".dds");
                texturePath = LevelImporter::RemoveGameFromPath(texturePath);
                std::shared_ptr<Texture> texture = Engine::assetLibrary->GetAsset<Texture>(texturePath);
                std::string name = parameter["Name"].get<std::string>() + "Texture";
                material->SetTexture(name, texture);
                break;
            }
            case 8: // bool
            {
                std::string valueName = "MB_" + parameter["Name"].get<std::string>();
                unsigned val = 0;

                if (parameter["Value"].get<bool>())
                    val = 1;

                material->SetValue(valueName, val);
                break;
            }
            default:
                LOG("{} has Unknown parameter type {} tell Josef what it is please!!", parameter["Name"].get<std::string>(), parameter["Type"].get<int>());
                break;
            }
        }
        AddMaterial(slot, material);
        slot++;
    }

    return true;
}

bool Geometry::Load(const std::string& aFBXPath, const CommonUtilities::Matrix4f& aTransformMatrix)
{
    mesh = Engine::assetLibrary->GetAsset<Mesh>(aFBXPath);
    transform = aTransformMatrix;
   
    std::shared_ptr<MaterialInstance> defMat = MaterialInstance::Create("Default material", Engine::assetLibrary->GetDefaultAsset<Material>());
    materials.resize(mesh->GetNumMaterialsSlots(), defMat);
    
    return true;
}

CommonUtilities::Vector4f Geometry::GetBoundingSphereWorldSpace() const
{
     Vector3f center = transform.TransformPoint(mesh->GetBoundingSphere().ToXYZ());
    center = GetEntity()->GetTransform()->TransformPoint(center);
    float radius = Mathf::Max(mesh->GetBoundingSphere().w,1);
    Vector3f scale = GetEntity()->GetTransform()->myScale * transform.myScale;
    radius *= Mathf::Max(scale.x, Mathf::Max(scale.y, scale.z));
    Vector4f sphere(center.x, center.y, center.z, radius);
    return sphere;
}

CommonUtilities::Matrix4f Geometry::GetObjectToWorldMatrix() const
{
    Matrix4f mat = GetEntity()->GetTransform()->GetModelToWorld();
    mat = transform.GetModelToWorld() * mat;
    return mat;
}
