#include "Engine.pch.h"
#include "AssetExporter.h"
#include <fstream>
#include <Scene/Animation/Animation.h>
#include <Config/Config.h>
#include <ResourceSystem/ModelLoader.h>


bool AssetExporter::ExportMesh(Mesh& aMesh, const char* aFile)
{
    //std::filesystem::path filename = aFile;
    //filename.replace_extension(".jack");
    FILE* file = nullptr;
    fopen_s(&file, aFile, "wb+");
    Serializer serializer;
    serializer.filePtr = file;
    serializer.isReading = false;
    aMesh.Serialize(&serializer);
    fclose(file);
    return false;
}

bool AssetExporter::ExportAnimation(Animation& aAnimation, const char* aFile)
{
    FILE* file = nullptr;
    errno_t error = fopen_s(&file, aFile, "wb+");
    if(!error){
        Serializer serializer;
        serializer.filePtr = file;
        serializer.isReading = false;
        sz::Serialize(&serializer, aAnimation);
        fclose(file);
        return true;
    }
    return false;
}


namespace sz
{

void Serialize(Serializer* aSerializer, std::string& inoutString)
{
    if (aSerializer->isReading)
    {
        unsigned nameSize = 0;
        fread(&nameSize, sizeof(unsigned), 1, aSerializer->filePtr);
        inoutString.resize(nameSize);
        fread(inoutString.data(), sizeof(char) * inoutString.size(), 1, aSerializer->filePtr);
    }
    else
    {
        unsigned nameSize = static_cast<unsigned>(inoutString.size());
        fwrite(&nameSize, sizeof(unsigned), 1, aSerializer->filePtr);
        fwrite(inoutString.data(), sizeof(char) * inoutString.size(), 1, aSerializer->filePtr);
    }
}

void Serialize(Serializer* aSerializer, Animation& inoutAnimation)
{
    if (aSerializer->isReading)
    {

        fread(&inoutAnimation.duration, sizeof(float), 1, aSerializer->filePtr);
        fread(&inoutAnimation.framesPerSecond, sizeof(float), 1, aSerializer->filePtr);
        unsigned numFrames = 0;
        fread(&numFrames, sizeof(numFrames), 1, aSerializer->filePtr);
        inoutAnimation.frames.resize(numFrames);
        for (unsigned i = 0; i < numFrames; i++)
        {
            Animation::Frame& frame = inoutAnimation.frames.at(i);
            unsigned numTransforms = 0;
            fread(&numTransforms, sizeof(numTransforms), 1, aSerializer->filePtr);
            for (unsigned t = 0; t < numTransforms; t++)
            {
                std::string name;
                Serialize(aSerializer, name);
                CommonUtilities::Matrix4f matrix;
                fread(&matrix, sizeof(matrix), 1, aSerializer->filePtr);
                frame.transforms.insert({ name,matrix });
            }
        }
    }
    else
    {
        fwrite(&inoutAnimation.duration, sizeof(float), 1, aSerializer->filePtr);
        fwrite(&inoutAnimation.framesPerSecond, sizeof(float), 1, aSerializer->filePtr);
        unsigned numFrames = static_cast<unsigned>(inoutAnimation.frames.size());
        fwrite(&numFrames, sizeof(numFrames), 1, aSerializer->filePtr);

        for (unsigned i = 0; i < numFrames; i++)
        {
            Animation::Frame& frame = inoutAnimation.frames.at(i);
            unsigned numTransforms = static_cast<unsigned>(frame.transforms.size());
            fwrite(&numTransforms, sizeof(numTransforms), 1, aSerializer->filePtr);
            for (auto&[name, matrix]:frame.transforms)
            {
                Serialize(aSerializer, const_cast<std::string&>(name));
                fwrite(&matrix, sizeof(matrix), 1, aSerializer->filePtr);
            }
        }

    }
}

}

void AssetExporter::ConvertAssets(bool aForceConversion)
{
    namespace fs = std::filesystem;
    auto assetPath = Config::ResolveDataPath("");
    for (const fs::directory_entry& dir_entry : fs::recursive_directory_iterator(assetPath))
    {
        if (!dir_entry.is_regular_file()) continue;
        if (dir_entry.path().extension().compare(".fbx") != 0) continue;
        if (dir_entry.path().filename().generic_string().starts_with("A_"))
        {

            auto path = dir_entry.path();

            path.replace_extension(".anim");
            bool convert = false;
            if (std::filesystem::exists(path))
            {
                auto fbxTime = std::filesystem::last_write_time(dir_entry);
                auto animTime = std::filesystem::last_write_time(path);
                convert = fbxTime > animTime;
            }
            else
            {
                convert = true;
            }
            if (aForceConversion || convert)
            {
                LOG("Exporting animation");
                Animation animation;
                ModelLoader::Get().LoadAnimationInternal(dir_entry.path(), animation);
                AssetExporter::ExportAnimation(animation, path.generic_string().c_str());
            }
        }
        else
        {

            auto path = dir_entry.path();
            path.replace_extension(".mesh");

            bool convert = false;
            if (std::filesystem::exists(path))
            {
                auto fbxTime = std::filesystem::last_write_time(dir_entry);
                auto animTime = std::filesystem::last_write_time(path);
                convert = fbxTime > animTime;
            }
            else
            {
                convert = true;
            }
            if (aForceConversion || convert)
            {
                LOG("Exporting mesh");
                Mesh mesh;
                ModelLoader::Get().LoadFromFileInternal(dir_entry.path(), mesh);
                AssetExporter::ExportMesh(mesh, path.generic_string().c_str());
            }


        }
    }
    LOG("Asset Converting done");
}

