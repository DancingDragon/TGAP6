#pragma once
#include <atomic>
#include <thread>

struct PerfProfEntry
{
	int id = 0;
	size_t time = 0;
	const char* name;
	std::thread::id threadId;
	bool begin = true;
};

class Profiler
{

public:
	Profiler();

	~Profiler();


	void BeginFrame();
	void EndFrame();
	void SaveFrame();

	static int BeginEntry(const PerfProfEntry& aEntry);
	static void EndEntry(const PerfProfEntry& aEntry);


	static size_t GetTime();

private:
	static const int MaxEntries = 100000;
	static PerfProfEntry* entries;
	static std::atomic_int currentWrite;
	static bool saveFrame;
};

class ScopedEntry
{
	const char* myName;
	int myId;
public:
	ScopedEntry(const char* aName);
	~ScopedEntry();
};

//#define SCOPED_PERFPROF ScopedEntry entry__LINE__ (__func__);
//#define SCOPED_PERFPROF
//#define SCOPED_PERFPROF_NAMED(name) ScopedEntry entry__LINE__((name));