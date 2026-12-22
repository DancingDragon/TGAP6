#include "CommonUtilities.pch.h"
#include "Logger.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <format>
#include <assert.h>
#include <filesystem>

Logger* Logger::ourInstance = nullptr;

Logger::Logger(const char* myFile) : myThread([this, myFile]() { LogWorker(myFile); })
{
	if (ourInstance != nullptr)
	{
		assert(false);
	}
	ourInstance = this;
	myMaxLevel = LogVerbosity::Verbose;
	myMaxFileLevel = LogVerbosity::Warning;
	//myLogStream
}

void Logger::Log(LogVerbosity aLogVerbosity, const std::string& aMessage)
{
	Logger& logger = Logger::Instance();
	if (aLogVerbosity <= logger.myMaxLevel)
	{
		switch (aLogVerbosity)
		{
		case LogVerbosity::Fatal:
			std::cout << "\033[91m";
			break;
		case LogVerbosity::Error:
			std::cout << "\033[91m";
			break;
		case LogVerbosity::Warning:
			std::cout << "\033[93m";
			break;
		case LogVerbosity::Log:
			std::cout << "\033[0m";
			break;
		case LogVerbosity::Verbose:
			std::cout << "\033[0m";
			break;
		default:
			break;
		}
		std::cout << aMessage << "\n\033[0m";
	}
	if (aLogVerbosity > logger.myMaxFileLevel)
	{
		return;
	}
	const std::time_t now = std::time(0);
	if (logger.myLogToFile)
	{
		std::lock_guard<std::mutex> lock(logger.myMutex);
		tm t_m;
		localtime_s(&t_m, &now);
		logger.myLogStream << std::put_time(&t_m, "[%T]");

		switch (aLogVerbosity)
		{
		case LogVerbosity::Fatal:
			logger.myLogStream << "[Fatal] ";
			break;
		case LogVerbosity::Error:
			logger.myLogStream << "[Error] ";
			break;
		case LogVerbosity::Warning:
			logger.myLogStream << "[Warning] ";
			break;
		case LogVerbosity::Log:
			logger.myLogStream << "[Log] ";
			break;
		case LogVerbosity::Verbose:
			logger.myLogStream << "[Verbose] ";
			break;
		default:
			break;
		}
		logger.myLogStream << aMessage << '\n';
	}
}

void Logger::Shutdown()
{
	myLogToFile = false;
	myThread.join();
}

void Logger::SetLogVerbosity(LogVerbosity aLogVerbosity)
{
	myMaxLevel = aLogVerbosity;
}

void Logger::SetLogVerbosityFile(LogVerbosity aLogVerbosity)
{
	myMaxFileLevel = aLogVerbosity;
}

void Logger::LogWorker(const char* aFile)
{

	if (aFile == nullptr)
	{
		myLogToFile = false;
		return;
	}

	std::filesystem::path filePath(aFile);

	//Append dat and time to filename
	//const std::time_t now = std::time(0);
	//tm t_m;
	//std::string datetime(16, 'A');
	//localtime_s(&t_m, &now);
	//auto newSize = std::strftime(&datetime[0], datetime.size(), "%Y%m%d%H%M%S", &t_m);
	//datetime.resize(newSize);
	//std::string fileName = std::format("{}-{}{}", filePath.stem().string(), datetime, filePath.extension().string());
	//filePath.replace_filename(fileName);

	//app for append on the same file?
	std::ofstream filestream(filePath, std::ios_base::app);
	myLogToFile = filestream.is_open();


	while (filestream.is_open())
	{
		{
			std::lock_guard<std::mutex> lock(myMutex);
			myThreadStream.swap(myLogStream);
			//myLogStream.clear();	//does f all...
			myLogStream.str(std::string());
		}
		filestream << myThreadStream.str();

		if (!myLogToFile)
		{
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}

	filestream.close();
}

Logger& Logger::Instance()
{
	assert(ourInstance);
	return *ourInstance;
}