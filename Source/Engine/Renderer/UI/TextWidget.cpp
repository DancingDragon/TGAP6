#include <Engine.pch.h>
#include "TextWidget.h"

#include "TextWidget.h"

#include "Renderer/RHI/Objects/Vertex.h"

TextWidget::TextWidget(std::string_view aName)
    : myName(aName)
{}

TextWidget::~TextWidget()
{}

void TextWidget::SetText(std::string_view aText)
{
    if (myTextString != aText)
    {
        myTextString = aText;
        myIsDirty = true;
    }
}

void TextWidget::SetFont(const std::shared_ptr<Font>& aFont)
{
    myFont = aFont;

    if (myFont)
    {
        myMaterial = myFont->GetMaterial();
    }

    myIsDirty = true;
}
void TextWidget::SetFontMaterial(const std::shared_ptr<Material>& aMaterial)
{
    myMaterial = aMaterial;
}

void TextWidget::SetSize(float aPointSize)
{
    if (mySize != aPointSize)
    {
        mySize = aPointSize;
        myIsDirty = true;
    }
}

void TextWidget::SetZOrder(float aOrder)
{
    myZOrder = aOrder;
}

void TextWidget::SetBackgroundColor(const CommonUtilities::Vector4<float>& aColor)
{
    myBackground = aColor;
}

void TextWidget::SetDrawBackground(bool aDrawBackground)
{
    myDrawBackground = aDrawBackground;
}

void TextWidget::SetColor(const CommonUtilities::Vector4<float>& aColor)
{
    myColor = aColor;
}

void TextWidget::SetPosition(float X, float Y)
{
    myPosition.x = X;
    myPosition.y = Y;

    RebuildTextRenderMatrix();
}

CommonUtilities::Matrix4x4<float> TextWidget::GetTextRenderMatrix() const
{
    return myTextRenderMatrix;
}

bool TextWidget::RebuildGeometry()
{
    using namespace CommonUtilities;

    myVertices.clear();
    myIndecies.clear();

    if (myTextString.empty())
    {
        return false;
    }

    myVertices.reserve(myTextString.size() * 4 + 4);
    myIndecies.reserve(myTextString.size() * 4 + 4);

    //Calc background Quad later;

    //Negative cuz origgo is gonna be moved to top left for UI
    const Vector4<float> lineOffset = Vector4f(0, -myFont->GetLineHeight(), 0, 0);

    Vector4<float> cursor = Vector4<float>::zero;

    Vector4<float> color = myColor;

    unsigned row = 0;

    for (size_t p = 0; p < myTextString.size(); ++p)
    {
        const char c = myTextString[p];

        switch (c)
        {
            case '\n':
            {
                ++row;
                cursor = Vector4<float>::zero;
                cursor.y = lineOffset.y * 2;
                continue;
            }
            case ' ':
            {
                if (const Font::Glyph* glyph = myFont->GetGlyph(c))
                {
                    const Vector4<float> advance = Vector4<float>(glyph->Advance, 0, 0, 0);
                    cursor += advance;
                }
                continue;
                //Stuff for coloring and such later.
            }
        }

        if (const Font::Glyph* glyph = myFont->GetGlyph(c))
        {
            const unsigned currentVxCount = static_cast<unsigned>(myVertices.size());

            Vertex v1, v2, v3, v4;
            v1.position = Vector4<float>(glyph->PlaneBounds.Left, glyph->PlaneBounds.Top, 0, 1) + cursor + lineOffset;
            v1.uv0 = { glyph->AtlasBounds.Left, 1 - glyph->AtlasBounds.Top };
            v1.color = color;
            v1.boneIDs.x = 0; // Use this to tell the glyph and background vertices apart, not needed if you dont need to render a background

            v2.position = Vector4<float>(glyph->PlaneBounds.Right, glyph->PlaneBounds.Top, 0, 1) + cursor + lineOffset;
            v2.uv0 = { glyph->AtlasBounds.Right, 1 - glyph->AtlasBounds.Top };
            v2.color = color;
            v2.boneIDs.x = 0;

            v3.position = Vector4<float>(glyph->PlaneBounds.Right, glyph->PlaneBounds.Bottom, 0, 1) + cursor + lineOffset;
            v3.uv0 = { glyph->AtlasBounds.Right, 1 - glyph->AtlasBounds.Bottom };
            v3.color = color;
            v3.boneIDs.x = 0;

            v4.position = Vector4<float>(glyph->PlaneBounds.Left, glyph->PlaneBounds.Bottom, 0, 1) + cursor + lineOffset;
            v4.uv0 = { glyph->AtlasBounds.Left, 1 - glyph->AtlasBounds.Bottom };
            v4.color = color;
            v4.boneIDs.x = 0;

            //TextBoundsLaterCheck...
            //if (v2.position.x > textBounds.x)
            //{
            //    textBounds.X = v2.position.x;
            //}
            //if (v2.position.y < textBounds.y)
            //{
            //    textBounds.y = v2.position.y;
            //}

            myVertices.emplace_back(v1);
            myVertices.emplace_back(v2);
            myVertices.emplace_back(v3);
            myVertices.emplace_back(v4);

            myIndecies.emplace_back(currentVxCount + 0);
            myIndecies.emplace_back(currentVxCount + 1);
            myIndecies.emplace_back(currentVxCount + 2);
            myIndecies.emplace_back(currentVxCount + 0);
            myIndecies.emplace_back(currentVxCount + 2);
            myIndecies.emplace_back(currentVxCount + 3);

            const Vector4<float> advance = Vector4<float>(glyph->Advance, 0, 0, 0);
            cursor += advance;
        }
    }

    return true;
}

void TextWidget::RebuildTextRenderMatrix()
{
    //Derive Pixel Size from points and opt;
    const float pointSize = mySize;
    const float dpi = 96.0f;
    const float fontPixelHeight = pointSize * (dpi / 72.0f);

    myTextRenderMatrix = CommonUtilities::Matrix4x4<float>::CreateScale(fontPixelHeight, -fontPixelHeight, 1.0f) * CommonUtilities::Matrix4x4<float>::CreateTranslation(myPosition.x, myPosition.y, 0);
}
