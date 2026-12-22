#include <Engine.pch.h>
#include "Font.h"

const Font::Glyph* Font::GetGlyph(char aCharacter) const
{
    auto it = myGlyphs.find(aCharacter);
    if (it != myGlyphs.end())
    {
        return &it->second;
    }
    return nullptr;
}