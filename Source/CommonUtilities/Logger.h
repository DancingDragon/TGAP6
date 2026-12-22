#pragma once
#include <string>
#include <sstream>
#include <format>
#include <mutex>
//#include <vector>

#include "VectorFormatters.hpp"

enum class LogVerbosity :uint8_t
{
	Fatal,
	Error,
	Warning,
	Log,
	Verbose
};

class Logger
{
public:

	Logger(const char* myFile = nullptr);


	static void Log(LogVerbosity aLogVerbosity, const std::string& aMessage);

	template<typename ...Args>
	static void Log(LogVerbosity aLogVerbosity, const std::string& aMessage, Args&& ...args);

	void Shutdown();
	void SetLogVerbosity(LogVerbosity aLogVerbosity);
	void SetLogVerbosityFile(LogVerbosity aLogVerbosity);


private:
	void LogWorker(const char* myFile);
	bool myLogToFile = false;
	std::mutex myMutex;
	std::thread myThread;
	//std::vector<std::string> myLog;
	//std::vector<std::string> myLogQueue;

	std::stringstream myLogStream;
	std::stringstream myThreadStream;

	LogVerbosity myMaxLevel;
	LogVerbosity myMaxFileLevel;
	static Logger& Instance();
	static Logger* ourInstance;
};

template<typename ...Args>
inline void Logger::Log(LogVerbosity aLogVerbosity, const std::string& aMessage, Args&& ...args)
{
	const std::string log = std::vformat(aMessage, std::make_format_args(args...));
	Log(aLogVerbosity, log);
}


#define LOG(Message, ...) Logger::Log(LogVerbosity::Log, Message, ##__VA_ARGS__);
#define LOG_ERROR(Message, ...) Logger::Log(LogVerbosity::Error, Message, ##__VA_ARGS__);
#define LOG_WARN(Message, ...) Logger::Log(LogVerbosity::Warning, Message, ##__VA_ARGS__);