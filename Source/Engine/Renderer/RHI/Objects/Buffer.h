#pragma once
#include <string>
#include <wrl/client.h>
#include "Renderer/RHI/RHIStructs.h"

struct ID3D11Buffer;
struct ID3D11UnorderedAccessView;
struct ID3D11ShaderResourceView;

class Buffer
{
	friend class RHI;
	friend class GraphicsCommandList;
public:
	Buffer();

	Buffer(const Buffer& aBuffer);
	Buffer(Buffer&& other) noexcept;

	~Buffer();

	Buffer& operator=(Buffer&& other) noexcept;
	Buffer& operator=(const Buffer& aOther);

	bool IsValid() const;
	void Invalidate();

private:
	std::string myName;
	Microsoft::WRL::ComPtr<ID3D11Buffer> myBuffer;
	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> myUav = nullptr;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> mySrv = nullptr;
	size_t mySize;
	unsigned int myStride;
	BufferType myType;
};