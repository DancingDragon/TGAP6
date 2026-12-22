#include <Engine.pch.h>
#include "Config.h"
#include <Logger.h>
#include <StringHelpers.h>
#include <fstream>

constexpr const char* ConfigPath = "config.txt";

void Config::Init()
{
    std::filesystem::path configFilePath = ConfigPath;
    std::ifstream configFile(configFilePath);
    std::string line;
    if (configFile.is_open()) {

        while (std::getline(configFile, line)) {
            size_t splitIndex = line.find(' ');
            if (std::string::npos == splitIndex)
            {
                continue;
            }
            size_t splitCount = line.length() - splitIndex;
            std::string data = CommonUtilities::str::TrimCopy(line.substr(splitIndex, splitCount));
            std::string key = line.substr(0, splitIndex);
            bool isFloat = line.find('.', splitIndex) != std::string::npos;

            if (isFloat)
            {
                try
                {
                    float floatData = std::stof(data);
                    myConfigMap[key] = floatData;
                    continue;
                }
                catch (const std::exception& ex)
                {
                    ex;
                }
            }
            else
            {
                try
                {
                    int intData = std::stoi(data);
                    myConfigMap[key] = intData;
                    continue;
                }
                catch (const std::exception& ex)
                {
                    ex;
                }
            }


            myConfigMap[key] = data;
        }

        configFile.close();
    }
    else 
    {
        LOG("Unable to open config file!");
    }


    myDataPath = "../Content";
    if (!std::filesystem::exists(myDataPath))
    {
        LOG("Debug?");
        myDataPath = "../../Content";
    }

    if (!std::filesystem::exists(myDataPath))
    {
        LOG("No Data folder found");
    }
}


std::filesystem::path Config::GetDataPath(const std::filesystem::path& aRelativePath) const
{
    return myDataPath / aRelativePath;
}

void Config::WriteFile()
{
    LOG("Write to config file!");
    std::filesystem::path configFilePath = ConfigPath;
    std::ofstream configFile(configFilePath);
    if (configFile.is_open())
    {
        configFile << std::fixed << std::setprecision(10);
        for (const auto&[key, variant] : myConfigMap)
        {
            configFile << key << " " << std::visit([](const auto& arg) { return std::format("{}", arg); }, variant) << '\n';
        }
    }
}

CommandLineParser& Config::GetArgsParser()
{
    return Get().myArgsParser;
}

