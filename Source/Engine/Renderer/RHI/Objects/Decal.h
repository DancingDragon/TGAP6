#pragma once
#include <Scene/Component.h>
#include <memory>

class Texture;
class Mesh;
class MaterialInterface;

struct Decal : public Component
{
	void Init() override;
	std::shared_ptr<Mesh> mesh;
	std::shared_ptr<Texture> albedo;
	std::shared_ptr<Texture> normal;
	std::shared_ptr<MaterialInterface> material;
};