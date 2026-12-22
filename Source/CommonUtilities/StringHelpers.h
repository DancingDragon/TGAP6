#pragma once
#include <string>
#include <algorithm> 
#include <cctype>

namespace CommonUtilities
{
    namespace str {

    struct ConstCharCompare
    {
        bool operator()(char const* a, char const* b) const
        {
            return std::strcmp(a, b) < 0;
        }
    };

    //std::size_t hash_bytes(const void* data, std::size_t size) noexcept;
    //template <>
    //struct ConstCharHash<const char*>
    //{
    //    std::size_t
    //        operator()(const char* const s) const noexcept
    //    {
    //        return hash_bytes(s, std::strlen(s));
    //    }
    //};


	std::string WideToString(const wchar_t* aWideString);
	std::string WideToString(const std::wstring& aWideString);
	std::wstring StringToWide(const std::string& aString);
	std::wstring StringToWide(const char* aString);

    inline void ToLower(std::string& aString)
    {
        std::ranges::transform(aString, aString.begin(), [](char c) {return static_cast<char>(tolower(static_cast<int>(c))); });
    }


    inline void LeftTrim(std::string& s) {
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
            return !std::isspace(ch);
            }));
    }

    inline void RightTrim(std::string& s) {
        s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
            return !std::isspace(ch);
            }).base(), s.end());
    }

    inline void Trim(std::string& s) {
        RightTrim(s);
        LeftTrim(s);
    }

    inline std::string LeftTrimCopy(std::string s) {
        LeftTrim(s);
        return s;
    }

    inline std::string RightTrimCopy(std::string s) {
        RightTrim(s);
        return s;
    }

    inline std::string TrimCopy(std::string s) {
        Trim(s);
        return s;
    }
    }
}

