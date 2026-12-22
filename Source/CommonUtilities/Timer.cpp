#include "CommonUtilities.pch.h"
#include "Timer.h"
#include "GameTime.h"
#include "Math.hpp"


CommonUtilities::Timer::Timer()
	:myStartTime(std::chrono::high_resolution_clock::now())
	, myPreviousTime(std::chrono::high_resolution_clock::now())
	, myDeltaTime(0)
	, myTotalTime(0)
{

	Time::ourData.timeScale = 1.0f;
}

CommonUtilities::Timer::~Timer()
{
}

void CommonUtilities::Timer::Update()
{
	auto now = std::chrono::high_resolution_clock::now();
	std::chrono::duration<float> elapsed = now - myPreviousTime;
	myDeltaTime = elapsed.count();


	std::chrono::duration<double> totalElapsed = now - myStartTime;
	myTotalTime = totalElapsed.count();
	myPreviousTime = now;


	Time::ourData.unscaledDeltaTime = myDeltaTime;
	if (Time::ourData.timeScale > 0)
	{
		Time::ourData.deltaTime = Mathf::Max(std::numeric_limits<float>::epsilon(), myDeltaTime * Time::ourData.timeScale);
	}
	else if (Time::ourData.timeScale < 0)
	{
		Time::ourData.deltaTime = Mathf::Min(-std::numeric_limits<float>::epsilon(), myDeltaTime * Time::ourData.timeScale);
	}
	else
	{
		Time::ourData.deltaTime = 0;
	}
	Time::ourData.totalTime += Time::ourData.deltaTime; // how fast do we loose precition?
	Time::ourData.unscaledTotalTime = static_cast<float>(myTotalTime);

}

float CommonUtilities::Timer::GetDeltaTime() const
{
	return myDeltaTime;
}

double CommonUtilities::Timer::GetTotalTime() const
{
	return myTotalTime;
}
