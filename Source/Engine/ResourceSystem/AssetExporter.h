#pragma once
#include <Renderer/RHI/Objects/Mesh.h>

struct Animation;


struct Serializer
{
    int version = 0;
    bool isReading = false;
    FILE* filePtr = nullptr;
};

namespace AssetExporter
{
    void ConvertAssets(bool aForceConversion = false);
	bool ExportMesh(Mesh& aMesh, const char* aFile);
    bool ExportAnimation(Animation& aAnimation, const char* aFile);
}
namespace sz
{
	void Serialize(Serializer* aSerializer, std::string& inoutString);
	void Serialize(Serializer* aSerializer, Animation& inoutAnimation);

	template<typename T>
	void Serialize(Serializer* aSerializer, std::vector<T>& inoutVector) {
        if (aSerializer->isReading)
        {
            unsigned nameSize = 0;
            fread(&nameSize, sizeof(unsigned), 1, aSerializer->filePtr);
            inoutVector.resize(nameSize);
            fread(inoutVector.data(), sizeof(T) * inoutVector.size(), 1, aSerializer->filePtr);
        }
        else
        {
            unsigned nameSize = static_cast<unsigned>(inoutVector.size());
            fwrite(&nameSize, sizeof(unsigned), 1, aSerializer->filePtr);
            fwrite(inoutVector.data(), sizeof(T) * inoutVector.size(), 1, aSerializer->filePtr);
        }
	}
}


