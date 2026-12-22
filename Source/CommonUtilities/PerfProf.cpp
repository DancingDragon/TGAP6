#include "CommonUtilities.pch.h"
#include "PerfProf.h"
#include <windows.h>
#include <profileapi.h>
#include <fstream>


PerfProfEntry* Profiler::entries = nullptr;
std::atomic_int Profiler::currentWrite = 0;
bool Profiler::saveFrame = false;


Profiler::Profiler()
{
	entries = new PerfProfEntry[MaxEntries]; //lots
	currentWrite = 0;
	saveFrame = false;
}
Profiler::~Profiler()
{
	delete[] entries;
}

void Profiler::BeginFrame()
{
	currentWrite.store(0);
	saveFrame = false;
}

void Profiler::EndFrame()
{
	if (!saveFrame)
	{
		return;
	}
	saveFrame = false;
	int length = currentWrite.load();

	if (length == 0) return;
	std::ofstream myfile;
	myfile.open("perfprof_test.csv");

	myfile << "id;name;thread;time;begin; \n";
	for (int i = 0; i < length; i++)
	{
		const PerfProfEntry& entry = entries[i];
		myfile << entry.id << ";" << entry.name << ";" << entry.threadId << "; " << entry.time << "; " << entry.begin << ";\n";
	}

	myfile.close();

}

void Profiler::SaveFrame()
{
	saveFrame = true;
}

int Profiler::BeginEntry(const PerfProfEntry& aEntry)
{
	int pos = currentWrite.fetch_add(1);
	if (pos >= MaxEntries) return -1;
	entries[pos] = aEntry;
	entries[pos].begin = true;
	entries[pos].id = pos;
	return pos;
}

void Profiler::EndEntry(const PerfProfEntry& aEntry)
{
	int pos = currentWrite.fetch_add(1);
	if (pos >= MaxEntries) return;
	entries[pos] = aEntry;
	entries[pos].begin = false;
}

size_t Profiler::GetTime()
{
	LARGE_INTEGER ticks;
	QueryPerformanceCounter(&ticks);
	size_t time = ticks.QuadPart;
	//size_t time = 0;
	return time;
}

ScopedEntry::ScopedEntry(const char* aName)
:myName(aName)
{
	PerfProfEntry entry;
	entry.name = myName;
	entry.threadId = std::this_thread::get_id();
	entry.begin = true;
	entry.time = Profiler::GetTime();
	myId = Profiler::BeginEntry(entry);
}


ScopedEntry::~ScopedEntry()
{
	PerfProfEntry entry;
	entry.name = myName;
	entry.threadId = std::this_thread::get_id();
	entry.begin = false;
	entry.time = Profiler::GetTime();
	entry.id = myId;
	Profiler::EndEntry(entry);
}