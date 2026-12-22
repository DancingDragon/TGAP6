#include <Engine.pch.h>
#include "UILoader.h"
#include <Engine.h>
#include <ResourceSystem/AssetLibrary.h>
#include "../Renderer.h"

UILoader::UILoader() = default;
UILoader::~UILoader() = default;

//void UILoader::LoadSprite(SpriteInstanceData& aSpriteInstance/*, const std::string& aName, CommonUtilities::Vector2<float> aPosition, bool anOverrideSize, CommonUtilities::Vector2f aSize, std::shared_ptr<MaterialInterface> aMaterial, bool isVisible*/)
//{
//
//	/*tempInstanceData.Name = aSpriteInstance.Name;
//
//	aSpriteInstance.Name = aName;
//	aSpriteInstance.myPosition = aPosition;
//	aSpriteInstance.myMaterial = aMaterial;
//	aSpriteInstance.isVisible = isVisible;
//	aSpriteInstance.myIsDirty = true;
//
//
//	if (!aMaterial)
//	{
//		LOG_ERROR("Sprite {} has no material set",aName)
//		return;
//	}
//	if (anOverrideSize)
//	{
//		aSpriteInstance.mySize = aSize;
//		return;
//	}*/
//
//	/*ID3D11ShaderResourceView* srv = aMaterial->GetTexture(0)->GetShaderResourceView();
//
//	if (srv)
//	{
//		Microsoft::WRL::ComPtr<ID3D11Resource> resource;
//		srv->GetResource(&resource);
//
//		if (resource)
//		{
//			Microsoft::WRL::ComPtr<ID3D11Texture2D> txt;
//			if (SUCCEEDED(resource.As(&txt)) && txt)
//			{
//				D3D11_TEXTURE2D_DESC desc;
//				txt->GetDesc(&desc);
//
//				aSpriteInstance.mySize = (static_cast<float>(desc.Width), static_cast<float>(desc.Height)) * aSize;
//			}
//		}
//	}*/
//
//}

std::shared_ptr<TextWidget> UILoader::LoadFont(const char* aName, const char* anText, const char* anPathToJson, int aSize, CommonUtilities::Vector2<float> aPosition)
{
	std::shared_ptr<Font> tempFont = Engine::assetLibrary->GetAsset<Font>(anPathToJson);

	auto textWidget = std::make_shared<TextWidget>(aName);
	textWidget->SetFont(tempFont);
	textWidget->SetSize(static_cast<float>(aSize));
	textWidget->SetPosition(aPosition.x, aPosition.y);
	textWidget->SetText(anText);

	return textWidget;
}

CommonUtilities::Vector2<float> UILoader::InternalCalculateTextureSize(SpriteInstanceData& aSpriteInstance)
{
	ID3D11ShaderResourceView* srv = aSpriteInstance.Material->GetTexture(0)->GetShaderResourceView();

	if (aSpriteInstance.Size.x > 0.0f || aSpriteInstance.Size.y > 0.0f)
	{
		if (aSpriteInstance.Scale.x >= 1.0f || aSpriteInstance.Scale.y >= 1.0f)
		{
			aSpriteInstance.Size.x *= aSpriteInstance.Scale.x;
			aSpriteInstance.Size.y *= aSpriteInstance.Scale.y;

			return aSpriteInstance.Size;
		}

		return aSpriteInstance.Size;
	}

	if (srv)
	{
		Microsoft::WRL::ComPtr<ID3D11Resource> resource;
		srv->GetResource(&resource);

		if (resource)
		{
			Microsoft::WRL::ComPtr<ID3D11Texture2D> txt;
			if (SUCCEEDED(resource.As(&txt)) && txt)
			{
				D3D11_TEXTURE2D_DESC desc;
				txt->GetDesc(&desc);

				aSpriteInstance.Size = CommonUtilities::Vector2<float>(static_cast<float>(desc.Width) * aSpriteInstance.Scale.x, static_cast<float>(desc.Height) * aSpriteInstance.Scale.y);
			}
		}
	}

	return aSpriteInstance.Size;
}

void UILoader::SetSpriteInstanceVisible(SpriteInstanceData& aSpriteInstance, bool aIsVisible)
{
	if (aSpriteInstance.isVisible != aIsVisible)
	{
		aSpriteInstance.isVisible = aIsVisible;
		aSpriteInstance.IsDirty = true;
	}
}

void UILoader::ToggleSpriteInstanceVisible(SpriteInstanceData& aSpriteInstance)
{
	aSpriteInstance.isVisible = !aSpriteInstance.isVisible;
	aSpriteInstance.IsDirty = true;
}

bool UILoader::LoadFromAsset(const std::filesystem::path& aJsonPath, std::shared_ptr<Font>& outFont)
{
	outFont = std::make_shared<Font>();

	// 1. Load the font glyph/metrics data via your existing renderer or parser function
	// Assuming aJsonPath has a matching .dds texture next to it, or you derive the path:
	std::filesystem::path texturePath = aJsonPath;
	texturePath.replace_extension(".dds");

	// 2. Call your engine's font creation function
	// (Passing outFont directly if your renderer expects it)
	Engine::renderer->CreateAFont(aJsonPath.string(), texturePath.string(), *outFont);

	// 3. Create the preset MaterialDescription for fonts
	MaterialDescription fontMatDesc;
	fontMatDesc.domain = MaterialDomain::Font;
	fontMatDesc.name = "FontMaterial";
	fontMatDesc.shadingModel = ShadingModel::UI;
	fontMatDesc.blendMode = BlendMode::Opaque;

	std::shared_ptr<Material> fontMaterial = std::make_shared<Material>();
	Engine::renderer->CreateMaterial(fontMatDesc, *fontMaterial);

	// 4. Fetch the texture using your AssetLibrary
	std::shared_ptr<Texture> fontTexture = Engine::assetLibrary->GetAsset<Texture>(texturePath);
	fontMaterial->SetTexture("FontTexture", fontTexture);

	// 5. Assign the material to the font object so TextWidget can grab it automatically 
	outFont->SetMaterial(fontMaterial);

	return true;
}