#pragma once
#include <array>
#include "Objects/Texture.h"
#include "RHI.h"



class GBuffer
{
	friend class RHI;
	friend class GraphicsCommandList;

public:
	GBuffer();
	~GBuffer();

	// Pointer to the first texture in myTextures.
	const Texture* GetTextures() const { return myTextures.data(); }
	//const Texture* const * GetTextureArray() const { return &myTextures[0]; }
	// Number of textures available.
	static constexpr int NumGBufferTargets = 5;

private:

	std::array<Texture, NumGBufferTargets> myTextures;
	std::string myName;
};

// This goes in the RHI source file. Don't forget to add it to header as well and forward declare GBuffer!
