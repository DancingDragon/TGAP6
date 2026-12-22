#pragma once
#include <string>
#include <filesystem>
#include <functional>
#include <EnumHelper.h>


struct Viewport
{
	float topLeftX = 0;
	float topLeftY = 0;
	float width = 0;
	float height = 0;
	float minDepth = 0;
	float maxDepth = 1;
};

enum class ShaderType
{
	Unknown,
	Vertex,
	Geometry,
	Pixel,
	Compute
};

using IncludeCallback = std::function<bool(std::string&)>;

struct ShaderCompileDescription
{
	ShaderType type = ShaderType::Unknown;
	std::filesystem::path filePath;
	std::filesystem::path shaderRoot;
	bool compileDebug = false;
	std::string entry = "main";
	IncludeCallback onIncludeCallback = nullptr;
};

enum class Topology : unsigned
{
	Undefined = 0,
	PointList = 1,
	LineList = 2,
	TriangleList = 4,
	TriangleStrip = 5,
};

enum class BufferType
{
	Unknown,
	VertexBuffer,
	IndexBuffer,
	ConstantBuffer,
	StructuredBuffer
};

enum class DepthStencilState
{
	ReadWrite,
	ReadOnly,
	Disabled
};



enum class DebugRenderMode : uint32_t
{
	None = 0,
	Albedo = 1,
	Roughness = 2,
	Metallic = 3,
	AmbientOcclusionTextures = 4,
	AmbientOcclusionScreen = 5,
	NormalsTangent = 6,
	NormalsWorld = 7,
	Shadows = 8,
	Count
};

struct VertexElementDesc
{
	std::string semanticName;
	unsigned semanticIndex = 0;
	unsigned format = 0;
};

enum PipelineStage
{
	PipelineStage_None = 0,
	PipelineStage_InputAssembler = 1 << 0,
	PipelineStage_VertexShader = 1 << 1,
	PipelineStage_GeometryShader = 1 << 2,
	PipelineStage_ComputeShader = 1 << 3,
	PipelineStage_Rasterizer = 1 << 4,
	PipelineStage_PixelShader = 1 << 5,
	PipelineStage_OutputMerger = 1 << 6,
	PipelineStage_BlendState = 1 << 7,
	PipelineStage_DepthStencilState = 1 << 8,

};

using PipelineStageFlags = unsigned;

enum class LayoutFormat
{
	R32G32B32A32_typeless,
	R32G32B32A32_float,
	R32G32B32A32_uint,
	R32G32B32A32_sint,
	R16G16B16A16_typeless,
	R16G16B16A16_float,
	R16G16B16A16_uint,
	R16G16B16A16_sint,
	R32G32B32_typeless,
	R32G32B32_float,
	R32G32B32_uint,
	R32G32B32_sint,
	R32G32_typeless,
	R32G32_float,
	R32G32_uint,
	R32G32_sint,
	R32_typeless,
	R32_float,
	R32_uint,
	R32_sint,
	D32_float, //depth float 32 same as R32(?) but drivers be like that
	R16G16_float,
	R16G16_uint
};

//enum BindFlags_
//{
//	BindFlags_None = 0,
//	BindFlags_ShaderResource = 8,
//	BindFlags_DepthStencil = 64,
//};
//
//using BindFlags = unsigned;

enum class BindFlags :unsigned
{
	None,
	ShaderResource = 8,
	RenderTarget = 32,
	DepthStencil = 64
};


//DEFINE_ENUM_CLASS_FLAG_OPERATORS(Flags, unsigned)
DEFINE_FLAG_OPERATORS(BindFlags)


/**
 * How this Material is Blended. Controls how a finished pixel is composited.
 */
enum class BlendMode : uint8_t
{
	Opaque = 0, // No blending, solid object.
	Alpha = 2,
	Additive = 3,
	// TODO: Add a clip blend?
	None,
	// More come here later
};

enum class Usage
{
	Default,
	Immutable,
	Dynamic,
	Staging
};

struct StructuredBufferDescription
{
	std::string name;
	size_t elementStride = 0;
	size_t elementCount = 0;
	void* initialData = nullptr;
	bool cpuAccessible = false;
};