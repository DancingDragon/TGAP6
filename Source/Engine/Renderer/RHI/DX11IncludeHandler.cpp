#include <Engine.pch.h>
#include "DX11IncludeHandler.h"
#include <fstream>
#include <ranges>
#include <Logger.h>

DX11IncludeHandler::DX11IncludeHandler(const std::filesystem::path& aShaderRoot, const std::filesystem::path& aShaderProgramPath, const IncludeCallback& aIncludeCallback)
	: myShaderRoot(aShaderRoot)
	, myShaderProgramPath(aShaderProgramPath)
	, myIncludeCallback(aIncludeCallback)
{

}

HRESULT DX11IncludeHandler::Open([[maybe_unused]] D3D_INCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID* ppData, UINT* pBytes)
{
	std::filesystem::path programPath;
	std::filesystem::path sourcePath = pFileName;

	std::string fileName = sourcePath.filename().string();
	std::ranges::transform(fileName, fileName.begin(), [](char c) {return static_cast<char>(std::tolower(static_cast<int>(c))); });

	std::string callBack = fileName;


	std::ostringstream outputStream;

	programPath = myShaderProgramPath.parent_path();
	namespace fs = std::filesystem;
	for (const fs::directory_entry& dir_entry : fs::recursive_directory_iterator(myShaderRoot))
	{
		if (dir_entry.is_regular_file())
		{

			std::string foundFileName = dir_entry.path().filename().string();
			std::ranges::transform(foundFileName, foundFileName.begin(), [](char c) {return static_cast<char>(std::tolower(static_cast<int>(c))); });
			if (foundFileName == fileName)
			{
				sourcePath = dir_entry.path();
				break;
			}
		}
	}
	
	bool replaced = false;
	if (myIncludeCallback)
	{
		if (myIncludeCallback(fileName))
		{
			replaced = true;
			sourcePath.replace_filename(fileName);
		}
	}

	
	if (!std::filesystem::exists(sourcePath))
	{
		std::string orig = pFileName;
		if (replaced)
		{
			outputStream << std::format("#pragma message(\"replaced failed: on include {} in {}\")\n", callBack, orig);
		}
		else
		{
			outputStream << std::format( "#pragma message(\"Shader failed : on include{}\")\n", orig);
		}
	}
	

	if (pParentData)
	{
		const auto it = myOpenFiles.find(pParentData);
		if (it != myOpenFiles.end())
		{
			const std::filesystem::path& parentPath = it->second.Path.parent_path();
			sourcePath = std::filesystem::weakly_canonical(parentPath / pFileName);

			if (!std::filesystem::exists(sourcePath))
			{
				sourcePath = std::filesystem::weakly_canonical(myShaderRoot / pFileName);
			}
		}
	}

	
	// Make sure the file exists.
	if (!std::filesystem::exists(sourcePath))
	{
		// Patch to try and show the correct file we were looking for.
		outputStream << "#pragma message(\"" << "Material Include Handler could not locate " << sourcePath.generic_string() << "\")\n";
		outputStream << "#pragma message(\"" << "While compiling: " << myShaderProgramPath.generic_string() << "\")\n";
		//outputStream << "#pragma message(\"" << "\t\t\tFor Material: " << myMaterialProgramPath.generic_string() << "\")\n";
		outputStream << "#error \"Material Include Handler reported error!\"\n";
		//error?
	}
	else
	{
		//LOG("Including: {}", sourcePath.generic_string());
		std::ifstream file(sourcePath, std::ios::binary);
		outputStream << file.rdbuf();
		file.close();
	}

	LiveFileInfo info;
	info.Data = outputStream.str();
	info.Path = sourcePath;

	myDependancies.insert(sourcePath);

	*ppData = info.Data.data();
	auto it = myOpenFiles.emplace(*ppData, std::move(info));
	*pBytes = static_cast<unsigned>(it.first->second.Data.size());

	return S_OK;
}

HRESULT DX11IncludeHandler::Close(LPCVOID pData)
{
	auto it = myOpenFiles.find(pData);
	if (it == myOpenFiles.end())
		return E_FAIL;

	myOpenFiles.erase(it);
	return S_OK;
}
