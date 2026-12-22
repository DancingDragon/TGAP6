#pragma once
#include <wrl/client.h>
#include "../RHIStructs.h"
#include <vector>

struct ID3D11RenderTargetView;
struct ID3D11DepthStencilView;
struct ID3D11ShaderResourceView;

class Texture
{
	friend class RHI;
	friend class GraphicsCommandList;
public:
	Texture();
	Texture(const Texture&);
	Texture& operator=(const Texture&);
	Texture(Texture&&);
	~Texture();

	const Viewport& GetViewport() const { return myViewport; }
	ID3D11ShaderResourceView* GetShaderResourceView() const { return myShaderResourceView.Get(); }

private:
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> myRenderTargetView;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> myDepthStencilView;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> myShaderResourceView;
	Viewport myViewport;
	std::string myName;
};

//using TextureList = std::vector<Texture>;