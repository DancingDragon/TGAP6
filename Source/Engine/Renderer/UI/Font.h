#pragma once
#include <CommonUtilities/Rectangle.h>
#include <unordered_map>
#include <Renderer/RHI/Objects/Texture.h>

#include <Renderer/Materials/Material.h>

class Font
{
	friend class Renderer;
	friend class UILoader;

public:

	//Pod object doesnt need constructor or deconstructor
	struct Glyph
	{
		//Character code for glyph.
		unsigned Unicode;

		//How much spacing we need for the next glyph.
		float Advance;

		//The size of the quad for this glyph in font space.
		CommonUtilities::RectangleF PlaneBounds;

		//The UV coordinates for this glyph.
		CommonUtilities::RectangleF AtlasBounds;
	};

private:
	//The Height of a line of text, in font units.
	float myLineHeight;

	//The maximum height above the line a glyph can reach.
	float myAscender;

	//The maximum height below the line a glyph can reach.
	float myDescender;

	std::unordered_map<char, Glyph> myGlyphs;
	Texture myAtlas;

	std::shared_ptr<Material> myMaterial;
public:

	void SetMaterial(std::shared_ptr<Material> aMaterial) { myMaterial = aMaterial; }
	std::shared_ptr<Material> GetMaterial() const { return myMaterial; }

	const Glyph* GetGlyph(char aGlyph) const;
	float GetLineHeight() const { return myLineHeight; }
	float GetAscender() const { return myAscender; }
	float GetDescender() const { return myDescender; }

};
