#include <Engine.pch.h>

#include "AnimationManager.h"

#include <ThirdParty/nlohmann/nlohmann/json.hpp>
#include <filesystem>
#include <fstream>

#include <Config/Config.h>
#include <iostream>

AnimationManager::AnimationManager()
{
	std::string path = "AnimationManager.json";
	path = Config::ResolveDataPath(path).string();

	std::ifstream file(path, std::ios::in);

	//std::cout << "Path" << path << std::endl;
	assert(file);
	nlohmann::json data;
	file >> data;

	file.close();
	
	for (auto& tree : data.items())
	{
		nlohmann::json& entity = tree.value();

		nlohmann::json& variablesArray = entity["Variables"];
		std::vector<AnimationVariable> variableNames;
		for (auto& variables : variablesArray.items())
		{
			bool isTrigger = false;
			
			if (variables.value()["Type"].get<std::string>() == "Trigger")
			{
				isTrigger = true;
			}

			//std::cout << "Variables: " << variables.value()["Name"] << std::endl;
			variableNames.emplace_back(
			variables.value()["Name"].get<std::string>(),
			isTrigger,
			false
			);
		}

		int offsetMin = entity.contains("OffsetRangeMin") ? entity["OffsetRangeMin"].get<int>() : 0;
		int offsetMax = entity.contains("OffsetRangeMax") ? entity["OffsetRangeMax"].get<int>() : 0;

		entity.value("Name", "Default");
		//std::cout << entity["Name"] << std::endl;
		std::string name = entity["Name"].get<std::string>();
		std::string startState = entity["Start state"].get<std::string>();

		AnimationTree animtree(std::move(name), startState, variableNames);
		animtree.SetFrameOffsetRange(offsetMin, offsetMax);
		myAnimationTrees.emplace_back(animtree);// Creates a tree
	}
}

AnimationTree* AnimationManager::GetAnimationTree(const std::string& aName)
{
	for (int i = 0; i < myAnimationTrees.size(); i++)
	{
		if (myAnimationTrees[i].GetName() == aName)
		{
			return &myAnimationTrees[i];
		}
	}

	std::cout << "No animation tree with the name '" << aName << "' exists!" << std::endl;
	return nullptr;
}
