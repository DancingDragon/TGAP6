#pragma once

#include <map>
#include <string>

// CommandLineParser is a simple command line parser that supports flags and options with one value.
// Permission to use, copy, modify, and distribute this software for any purpose is forbidden unless you tell me a funny joke

class CommandLineParser
{

public:

	bool Parse(int argc, char** argv);

	bool AddOption(const char* aOption);

	bool AddFlag(const char* aFlag);

	bool GetFlag(const char* aFlag);

	template<typename T>
	bool GetOption(const char* aOption, T& outValue)
	{
		if (myFlags.contains(aOption))
		{
			myError = "Option is a flag, not an option.";
			return false;
		}
		if (myOptions.contains(aOption))
		{
			return GetValue<T>(aOption, outValue);
		}
		myError = "Option not found.";
		return false;
	}

	const std::string& GetError() const;


private:
	struct cmp_str
	{
		bool operator()(char const* a, char const* b) const
		{
			return std::strcmp(a, b) < 0;
		}
	};
	std::map<const char*, bool, cmp_str> myFlags;
	std::map<const char*, std::string, cmp_str> myOptions;
	std::string myError;

	template<typename T>
	bool GetValue(const char* aOption, T& outValue)
	{
		myError = "Option Type not supported.";
		return false;
	}

	template<>
	bool GetValue(const char* aOption, float& outValue)
	{
		try
		{
			outValue = std::stof(myOptions.at(aOption));
		}
		catch (const std::exception&) //modern c++
		{
			myError = "Failed to convert option value to float. " + myOptions.at(aOption);
			return false;
		}
		return true;
	}

	template<>
	bool GetValue(const char* aOption, int& outValue)
	{
		try
		{
			outValue = std::stoi(myOptions.at(aOption));
		}
		catch (const std::exception&) //modern c++
		{
			myError = "Failed to convert option value to int. " + myOptions.at(aOption);
			return false;
		}
		return true;
	}

};