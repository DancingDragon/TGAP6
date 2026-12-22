#include <Engine.pch.h>
#include "Buffer.h"


Buffer::Buffer() :mySize(0), myStride(0), myType(BufferType::Unknown) {}
Buffer::~Buffer() = default;

Buffer::Buffer(const Buffer& aBuffer) = default;
Buffer& Buffer::operator=(const Buffer& aOther) = default;

bool Buffer::IsValid() const
{
	return myBuffer && myType != BufferType::Unknown;
}

Buffer::Buffer(Buffer&& other) noexcept = default;
Buffer& Buffer::operator=(Buffer&& other) noexcept = default;

void Buffer::Invalidate()
{
	myBuffer.Reset();
	myType = BufferType::Unknown;
}
