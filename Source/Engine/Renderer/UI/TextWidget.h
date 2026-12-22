#pragma once
#include <Renderer/RHI/Objects/Buffer.h>
#include <CommonUtilities/Transform.h>
#include "Font.h"
#include <Renderer/Materials/Material.h>

struct Vertex;

class TextWidget
{
	friend class Renderer;

public:
	TextWidget(std::string_view aName);
	~TextWidget();

	void SetText(std::string_view aText);
	void SetFont(const std::shared_ptr<Font>& aFont);
	void SetFontMaterial(const std::shared_ptr<Material>& aMaterial);
	void SetSize(float aPointSize);
	void SetZOrder(float aOrder);
	void SetBackgroundColor(const CommonUtilities::Vector4<float>& aColor);
	void SetDrawBackground(bool aDrawBackground);
	void SetColor(const CommonUtilities::Vector4<float>& aColor);
	void SetPosition(float X, float Y);

	CommonUtilities::Matrix4x4<float> GetTextRenderMatrix() const;

private:

	bool RebuildGeometry();
	void RebuildTextRenderMatrix();

	CommonUtilities::Vector2<float> myPosition;
	float myZOrder;
	float mySize;
	CommonUtilities::Vector4<float> myColor;
	CommonUtilities::Vector4<float> myBackground;

	CommonUtilities::Matrix4x4<float> myTextRenderMatrix;

	std::shared_ptr<Font> myFont;
	std::shared_ptr<Material> myMaterial;

	std::vector<Vertex> myVertices;
	std::vector<unsigned> myIndecies;

	mutable Buffer myVertexBuffer;
	mutable Buffer myIndexBuffer;

	//If text changed then recreate
	bool myIsDirty;

	bool myDrawBackground;

	std::string myName;
	std::string myTextString;
};

