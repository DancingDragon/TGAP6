#pragma once
#include "Scene/Entity.h"
#include <Logger.h>


class ComponentRegistry
{
public:
	std::map<std::string, std::function<Component* (EntityHandle)>> myRegistry;


	template <typename T>
	void Register(std::string aTypeName)
	{
		std::function<Component* (EntityHandle)> function = [](EntityHandle aHandle)
		{
				
			return aHandle->AddComponent<T>().Get();
		};

		myRegistry.emplace(aTypeName, std::move(function));

	}

	Component* CreateComponent(const std::string& aTypeName, EntityHandle aEntityHandle)
	{
		if (myRegistry.contains(aTypeName))
		{
			return myRegistry[aTypeName](aEntityHandle);
		}
		LOG("Component Type \"{}\" does not exist ", aTypeName);
		return nullptr;
	}
};
