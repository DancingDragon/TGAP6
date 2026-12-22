#pragma once
//#include <functional>
//#include <wrl.h>
#include "d3dcommon.h"
#include <string>
#include <filesystem>
#include <unordered_map>
#include <unordered_set>

#include "RHIStructs.h"


class DX11IncludeHandler : public ID3DInclude
{
public:
	DX11IncludeHandler(const std::filesystem::path& aShaderRoot, const std::filesystem::path& aShaderProgramPath, const IncludeCallback& aIncludeCallback);
	virtual ~DX11IncludeHandler() = default;

	HRESULT Open([[maybe_unused]] D3D_INCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID* ppData, UINT* pBytes) override;
	HRESULT Close(LPCVOID pData) override;

private:
	struct LiveFileInfo
	{
		std::string Data;
		std::filesystem::path Path;
	};

	std::unordered_map<const void*, LiveFileInfo> myOpenFiles;
	std::unordered_set<std::filesystem::path> myDependancies;

	std::filesystem::path myShaderRoot;
	std::filesystem::path myShaderProgramPath;
	IncludeCallback myIncludeCallback;
	//std::filesystem::path myMaterialProgramPath;
};
