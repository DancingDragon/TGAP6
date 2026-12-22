#include "CommandLineParser.h"

bool CommandLineParser::Parse(int argc, char** argv)
{
	for (int i = 1; i < argc; i++)
	{
		const char* arg = argv[i];
		if (myFlags.contains(arg))
		{
			myFlags.at(arg) = true;
		}
		else if (myOptions.contains(arg))
		{
			if (i + 1 < argc)
			{
				myOptions.at(arg) = argv[i + 1];
				i++;
			}
			else
			{
				// Option provided without a value
				//this could result in next argument being treated as a value...
			}
		}
		else
		{
			//unknown argument, ignore it
		}
	}
	return true;
}
bool CommandLineParser::AddOption(const char* aOption)
{
	if (myOptions.contains(aOption))
	{
		return false;
	}
	myOptions.insert({ aOption, "" });
	return true;
}

bool CommandLineParser::AddFlag(const char* aFlag)
{
	if (myFlags.contains(aFlag))
	{
		return false;
	}
	myFlags.insert({ aFlag, false });
	return true;
}

bool CommandLineParser::GetFlag(const char* aFlag)
{
	if (myFlags.contains(aFlag))
	{
		return myFlags.at(aFlag);
	}
	return false;
}

const std::string& CommandLineParser::GetError() const
{
	return myError;
}