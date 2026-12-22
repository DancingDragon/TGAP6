#include "CommonUtilities.pch.h"
#include "StringHelpers.h"

namespace CommonUtilities
{
namespace str 
{

std::string WideToString(const wchar_t* aWideString)
{
    size_t length = wcslen(aWideString);
    std::string result;
    result.resize(length);
    for (size_t i = 0; i < length; i++)
    {
        result[i] = static_cast<char>(aWideString[i]);
    }
    return result;
}

std::string WideToString(const std::wstring& aWideString)
{
    size_t length = aWideString.length();
    std::string result;
    result.resize(length);
    for (size_t i = 0; i < length; i++)
    {
        result[i] = static_cast<char>(aWideString[i]);
    }
    return result;
}

std::wstring StringToWide(const std::string& aString)
{
    size_t length = aString.length();
    std::wstring result;
    result.resize(length);
    for (size_t i = 0; i < length; i++)
    {
        result[i] = static_cast<char>(aString[i]);
    }
    return result;
}

std::wstring StringToWide(const char* aString)
{
    size_t length = std::strlen(aString);
    std::wstring result;
    result.resize(length);
    for (size_t i = 0; i < length; i++)
    {
        result[i] = static_cast<char>(aString[i]);
    }
    return result;
}




}
}