#include <Engine.pch.h>
#include "Engine.h"
#include <Scene/CustomComponentRegistry.h>
#include "DebugConsole.h"
#include "ThirdParty/ImGui/imgui.h"
#include "Input.h"
#include "ThirdParty/ImGui/imgui_internal.h"

static int InputCallback(ImGuiInputTextCallbackData* data);

DebugConsole::DebugConsole()
{
	myConsole.bind_cmd("clear", &DebugConsole::ClearConsoleLog, this);
	myTrieForCmds.Insert("clear");
	myTrieForCmds.Insert("help");
	myTrieForCmds.Insert("vars");
	myTrieForCmds.Insert("cmds");
	myTrieForCmds.Insert("get");
	myTrieForCmds.Insert("set");

};

DebugConsole::~DebugConsole() = default;

void DebugConsole::UnbindVariable(const std::string& aVariableName)
{
	myConsole.unbind_cvar(aVariableName);
}

void DebugConsole::UnbindCommand(const std::string& aCommand)
{
	myConsole.unbind_cmd(aCommand);
}

void DebugConsole::AddLevel(const char* aLevelName)
{
	myTrieForLevels.Insert(aLevelName);
}

void DebugConsole::ClearCommandLine(char(&aCommandLine)[128])
{
	strncpy_s(aCommandLine, "", sizeof(aCommandLine) - 1);
	aCommandLine[sizeof(aCommandLine) - 1] = 0;
}

void DebugConsole::ClearConsoleLog()
{
	myLog.clear();
}

void DebugConsole::Println(const std::string& aLine)
{
	myLog.push_front(aLine);
}

char* DebugConsole::GetTextBuffer()
{
	return myTextBuffer;
}

const std::vector<std::string>& DebugConsole::GetHistory() const
{
	return myHistory;
}

void DebugConsole::SendCommand(char(&aCommand)[128])
{
	std::stringstream ss;
	myConsole.execute(aCommand, ss);
	if (ss.str() != "")
	{
		std::string resultString = ss.str();
		myLog.push_front(std::move(resultString));
	}

	//only add if valid command?
	myHistory.push_back(aCommand);

}

void DebugConsole::Update()
{
	if (Input::IsKeyPressed(KeyCode::F7) || ImGui::IsKeyPressed(ImGuiKey_F7))
	{
		myConsoleOpen = !myConsoleOpen;
		if (!myConsoleOpen)
		{
			ImGui::SetKeyboardFocusHere(-1);
			myFocused = false;
		}
	}

	if (!myConsoleOpen)
		return;

	ImGui::SetNextWindowSize({ 500, 300 }, ImGuiCond_Once);
	ImGui::Begin("Console", 0, ImGuiWindowFlags_NoTitleBar);

	ImGui::SeparatorText("Console Input");
	{
		ImGui::PushItemWidth(ImGui::GetWindowWidth() - 20);

		if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsAnyItemActive() && !ImGui::IsMouseClicked(0) && myConsoleOpen)
		{
			ImGui::SetKeyboardFocusHere(0);
		}
		//ImGui::InputText("##ConsoleInput", command, IM_COUNTOF(command));

		ImGuiInputTextFlags inputTextFlags =
			ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_CallbackCompletion |
			ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackAlways;


		ImGui::InputText("##ConsoleInput", myTextBuffer, IM_COUNTOF(myTextBuffer), inputTextFlags, InputCallback, this);

		myFocused = ImGui::GetID("##ConsoleInput") == ImGui::GetActiveID();

		if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Enter))
		{
			std::string commandString{ myTextBuffer };
			std::string newLog = "> " + commandString;
			myLog.push_front(std::move(newLog));
			SendCommand(myTextBuffer);
			ClearCommandLine(myTextBuffer);
		}
	}

	ImGui::SeparatorText("Log");
	{
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		if (ImGui::BeginChild("##LogChild", ImVec2(-FLT_MIN, -FLT_MIN), ImGuiChildFlags_Borders))
		{
			for (size_t i = 0; i < myLog.size(); i++)
			{
				ImGui::Text(myLog[i].c_str());
			}
		}
		ImGui::PopStyleColor();
		ImGui::EndChild();
	}

	ImGui::End();
}

bool DebugConsole::Focused()
{
	return myFocused;
}
int InputCallback(ImGuiInputTextCallbackData* data)
{
	auto console = static_cast<DebugConsole*>(data->UserData);
	std::string word = console->GetTextBuffer();
	size_t startPos = word.find_first_not_of(' '); //this will find will mos likely be 0
	size_t endPos = word.find_last_not_of(' '); //

	std::string firstWord; //trimmed word

	if (startPos != std::string::npos && endPos != std::string::npos)
	{
		firstWord = word.substr(startPos, endPos + 1);
	}
	else
	{
		firstWord = word;
	}


	switch (data->EventFlag)
	{
	case ImGuiInputTextFlags_CallbackCompletion:
	{
		size_t startSubtrPos = firstWord.find_last_of(' ');
		std::string suggestion;
		if (startSubtrPos != std::string::npos )
		{
			std::string command = word.substr(0, startSubtrPos);
			std::string line = word.substr(startSubtrPos+1);
			if (command.compare("set") == 0 || command.compare("get") == 0)
			{
				if (console->myTrieForVars.HasSuggestion(line, suggestion))
				{
					data->DeleteChars(0, data->BufTextLen);
					data->InsertChars(0, (command + " " + suggestion).c_str()); //this is cursed but workd? Ideally suggestion should append to suggestion?
				}
			}
			else if (command.compare("load") == 0)
			{
				if (console->myTrieForLevels.HasSuggestion(line, suggestion))
				{
					data->DeleteChars(0, data->BufTextLen);
					data->InsertChars(0, (command + " " + suggestion).c_str());
				}
			}
			else if (command.compare("spawn") == 0)
			{
				for (auto& [name, _] : Engine::componentRegistry->myRegistry)
				{
					//data->DeleteChars(0, data->BufTextLen);
					//data->InsertChars(0, (command + " " + name).c_str());
					//break;
					if (name.starts_with(line))
					{
						data->DeleteChars(0, data->BufTextLen);
						data->InsertChars(0, (command + " " + name).c_str());
						break;
					}
				}
			}
		}
		else
		{
			if (console->myTrieForCmds.HasSuggestion(word, suggestion))
			{
				data->DeleteChars(0, data->BufTextLen);
				data->InsertChars(0, suggestion.c_str());
			}			
		}

	}
	break;
	case ImGuiInputTextFlags_CallbackHistory:
	{
		if (console->GetHistory().size() == 0)
		{
			return 0;
		}

		data->DeleteChars(0, data->BufTextLen);

		// Init history index
		if (console->HistoryIndex == -1)
		{
			console->HistoryIndex = static_cast<int>(console->GetHistory().size());
		}

		// Traverse history.
		if (data->EventKey == ImGuiKey_UpArrow)
		{
			console->HistoryIndex--;
		}
		else
		{
			console->HistoryIndex++;
		}
		console->HistoryIndex = console->HistoryIndex % console->GetHistory().size();

		std::string prevCommand = console->GetHistory()[console->HistoryIndex];

		// Insert commands.
		data->InsertChars(data->CursorPos, prevCommand.data());
		//data->InsertChars(data->CursorPos, (firstWord + ":" + secondWord).data());
	}
	break;
	default:
	break;
	}

	return 0;
}