#pragma once
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <filesystem>
#include <mutex>
#include <thread>

enum class FileEventType
{
	Added,
	Deleted,
	Changed
};
using CallbackFunk = std::function<void(const std::string&, FileEventType)>;

class FileWatcher
{
public:
	FileWatcher();
	~FileWatcher();
	static FileWatcher& Get();
	void Run();
	void SyncEvents();
	void StartWatch();
	void StopWatch();
	void AddFile(const std::string& aFilePath, CallbackFunk aCallback);
	void RemoveFile(const std::string& aFilePath);

private:
	std::unordered_map<std::string, std::filesystem::file_time_type> myPaths;
	std::unordered_set<std::string> myNonExistingPaths;
	std::unordered_map<std::string, CallbackFunk> myCallbacks;

	struct FileEvent
	{
		std::string filePath;
		FileEventType type;
	};

	std::vector<FileEvent> myEventQueue;
	std::chrono::duration<int, std::milli> myDelay;
	bool myIsRunning = false;
	std::mutex myMutex;
	std::mutex myAddMutex;
	std::optional<std::thread> myThread;
};