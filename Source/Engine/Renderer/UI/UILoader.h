#pragma once
#include <filesystem>
#include <memory>
#include <Renderer/RHI/Objects/Buffer.h>
#include "Renderer/RHI/Objects/Vertex.h"

#include "Font.h"
#include "TextWidget.h"

struct SpriteInstanceData;

class UILoader
{

public:
	//IF you want it as a singleton... I dont lol.
	//static UILoader& GetInstance();
	//static UILoader* myUILoaderInstance;

	UILoader();
	~UILoader();

//	static void LoadSprite(
//		SpriteInstanceData& aSpriteInstance/*,*/
///*		const std::string& aName,
//		CommonUtilities::Vector2<float> aPosition = {0.f, 0.f},
//		bool anOverrideSize = false,
//		CommonUtilities::Vector2<float> aSize = {1.f, 1.f},
//		std::shared_ptr<MaterialInterface> aMaterial = std::shared_ptr<MaterialInterface>(),
//		bool isVisible = false*/);

	static std::shared_ptr<TextWidget> LoadFont(
		const char* aName,
		const char* anText,
		const char* anPathToJson,
		int aSize,
		CommonUtilities::Vector2<float> aPosition);

	static CommonUtilities::Vector2<float> InternalCalculateTextureSize(SpriteInstanceData& aSpriteInstance);
	static void SetSpriteInstanceVisible(SpriteInstanceData& aSpriteInstance, bool aIsVisible);
	static void ToggleSpriteInstanceVisible(SpriteInstanceData& aSpriteInstance);

	static bool LoadFromAsset(const std::filesystem::path& aJsonPath, std::shared_ptr<Font>& outFont);


private:
};

struct SpriteInstanceData
{
	std::shared_ptr<MaterialInterface> Material;
	std::string Name;
	CommonUtilities::Vector2<float> Position = { 0.0f, 0.0f };

	//TODO:
	//CommonUtilities::Vector2<float> myPivot = { 0.5f, 0.5f };

	CommonUtilities::Vector2<float> Size = { 0.0f, 0.0f };
	CommonUtilities::Vector2<float> Scale = { 1.0f, 1.0f };

	//TODO:
	//CommonUtilities::Vector2<float> Anchor = { 0.0f, 0.0f };
	//CommonUtilities::Vector2<float> Offset = { 0.0f, 0.0f };

	float Zorder = 0.0f;
	bool isVisible = true;
	bool IsDirty = true;

	std::vector<Vertex> myVertices;
	std::vector<unsigned> myIndices;

	mutable Buffer myIndexBuffer;
	mutable Buffer myVertexBuffer;

	CommonUtilities::Vector2<float> CalculateTextureSize()
	{
		return UILoader::InternalCalculateTextureSize(*this);
	}
};