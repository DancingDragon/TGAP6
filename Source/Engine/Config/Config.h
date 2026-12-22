#pragma once
#include <filesystem>
#include <unordered_map>
#include <variant>
#include <Logger.h>
#include <cassert>
#include <ThirdParty/CommandLineParser/CommandLineParser.h>

class Config
{
public:
    static Config& Get()
    {
        static Config config;
        return config;
    }

	void Init();

	std::filesystem::path GetDataPath(const std::filesystem::path& aRelativePath) const;

    void WriteFile();

    template<typename T>
    bool GetOrAddValue(const std::string& aKey, T& outValue)
    {
        auto it = myConfigMap.find(aKey);
        if (it != myConfigMap.end())
        {
            if (std::holds_alternative<T>(it->second))
            {
                outValue = std::get<T>(it->second);
                return true; //no need to write to the file
            }
            else
            {
                LOG("missmatch data type");
            }
        }
        SetValue(aKey, outValue);
        return false;
    }

    //special case for float because you might read an Inf from the file if no dot is presen
    //want the ostream to format float with dot though...
    template<>
    bool GetOrAddValue(const std::string& aKey, float& outValue)
    {
        auto it = myConfigMap.find(aKey);
        if (it != myConfigMap.end())
        {
            if (std::holds_alternative<float>(it->second))
            {
                outValue = std::get<float>(it->second);
                return true; 
            }
            else if (std::holds_alternative<int>(it->second))
            {
                outValue = static_cast<float>(std::get<int>(it->second));
                return true;
            }
            else
            {
                LOG("missmatch data type");
            }
        }
        SetValue(aKey, outValue);
        return false;
    }

    template<>
    bool GetOrAddValue(const std::string& aKey, bool& outValue)
    {
        int i = outValue ? 1 : 0;
        bool result = GetOrAddValue<int>(aKey, i);
        outValue = (i != 0);
        return result;
    }


    template<typename T>
    void SetValue(const std::string& aKey, const T& aValue)
    {
        //aKey.find(' ')
        assert((aKey.find(' ') == std::string::npos) && "no space in the key pls");
        myConfigMap[aKey] = aValue;    
        WriteFile();
    }

    template<>
    void SetValue(const std::string& aKey, const bool& outValue)
    {
        int i = outValue ? 1 : 0;
        Set<int>(aKey, i);
    }




    template<typename T>
    static bool GetOrAdd(const std::string& aKey, T& outValue)
    {
        return Get().GetOrAddValue(aKey, outValue);
    }


    template<typename T>
    static void Set(const std::string& aKey, const T& aValue)
    {
        Get().Set<T>(aKey, aValue);
    }


    static std::filesystem::path ResolveDataPath(const std::filesystem::path& aRelativePath) 
    {
        return Get().GetDataPath(aRelativePath);
    }

    static std::filesystem::path ResolveShaderPath(const std::filesystem::path& aShaderFile)
    {
        std::filesystem::path path = Get().myDataPath;
        std::filesystem::path shaderpath = "Source/Engine/Shaders";
        return path.parent_path() / shaderpath / aShaderFile;
    }


    static CommandLineParser& GetArgsParser();

private:
	std::filesystem::path myDataPath;
	std::unordered_map<std::string, std::variant<float, int, std::string>> myConfigMap;
    CommandLineParser myArgsParser;
};