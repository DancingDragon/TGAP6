#pragma once
#include <any>
//#include <unordered_map>
#include <map>
#include <CommonUtilities/StringHelpers.h>

#include <CommonUtilities/Logger.h>

class Blackboard
{
public:
	Blackboard() = default;
	~Blackboard() = default;

	Blackboard(const Blackboard&) = delete;
	Blackboard(Blackboard&&) noexcept = default;
	Blackboard& operator=(const Blackboard&) = delete;
	Blackboard& operator=(Blackboard&&) noexcept = delete;

	template <typename T>
	void Set(const char* aKey, T&& someData);

	template <typename T>
	const T& Get(const char* aKey);

private:
	std::map<const char*, std::any, CommonUtilities::str::ConstCharCompare> myData;
};

template <typename T>
inline void Blackboard::Set(const char* aKey, T&& someData)
{
	myData.insert_or_assign(aKey, std::forward<T>(someData));
}

template <typename T>
inline const T& Blackboard::Get(const char* aKey)
{
	if (myData.contains(aKey))
	{
		return std::any_cast<const T&>(myData.at(aKey));
	}

	Logger::Log(LogVerbosity::Error, "\"{}\" does not exist in this blackboard!", aKey);
	return T();
}