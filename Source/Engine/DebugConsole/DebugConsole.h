#pragma once
#include "ThirdParty/NoclipDeveloperConsole/noclip.h"
#include <deque>
//#include <array>
#include <vector>
#include <Trie/Trie.h>
//struct ImGuiInputTextCallbackData;


//class CircularBuffer
//{
//public:
//	void Add(const std::string& aCommand);
//	const std::string& Get(int aIndex) const;
//	size_t Size() const;
//
//private:
//	int myHead = 0;
//	int myTail = 0;
//	std::array<std::string, 100> myHistory;
//};



class DebugConsole
{
public:
	DebugConsole();
	~DebugConsole();

	void Update();
	bool Focused();

	
	template<typename T>
	void BindVariable(const std::string& aVariableName, T* aVariable)
	{
		myConsole.bind_cvar(aVariableName, aVariable);
		myTrieForVars.Insert(aVariableName.c_str());
	}

	void UnbindVariable(const std::string& aVariableName);

	template<typename ... Args>
	void BindFunction(const std::string& aCommand, void(*aFunctionPointer)(Args ...))
	{
		myConsole.bind_cmd(aCommand, aFunctionPointer);
		myTrieForCmds.Insert(aCommand.c_str());
	}

	template<typename T, typename ... Args>
	void BindMemberFunction(const std::string& aCommand, void(T::*aFunctionPointer)(Args ...), T* aObjectInstance)
	{
		myConsole.bind_cmd(aCommand, aFunctionPointer, aObjectInstance);
		myTrieForCmds.Insert(aCommand.c_str());
	}

	void UnbindCommand(const std::string& aCommand);
	void Println(const std::string& aLine);

	char* GetTextBuffer();
	const std::vector<std::string>& GetHistory() const;
	int HistoryIndex = -1;

	void AddLevel(const char* aLevelName);

	Trie myTrieForLevels;
	Trie myTrieForVars;
	Trie myTrieForCmds;

private:
	void ClearCommandLine(char (& aCommandLine)[128]);
	void ClearConsoleLog();
	void SendCommand(char (& aCommand)[128]);

	char myTextBuffer[128] = "";

	noclip::console myConsole;


	bool myConsoleOpen = false;
	bool myFocused = false;
	std::deque<std::string> myLog;
	std::vector<std::string> myHistory;

};

