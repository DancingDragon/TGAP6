#include "CommonUtilities.pch.h"
#include "GameTime.h"
#include <limits>
Time::TimeData Time::ourData{};
float Time::GetDeltaTime()
{
	return ourData.deltaTime;
}

float Time::GetTotalTime()
{
	return ourData.totalTime;
}

float Time::GetTimeScale()
{
	return ourData.timeScale;
}

float Time::GetFixedDeltaTime()
{
	return ourData.scaledFixedDeltaTime;
}

void Time::SetFixedDeltaTime(float aFixedDeltaTime)
{
	ourData.fixedDeltaTime = aFixedDeltaTime;
	ourData.scaledFixedDeltaTime = ourData.timeScale * ourData.fixedDeltaTime;
}

void Time::SetTimeScale(float aTimeScale)
{
	ourData.timeScale = aTimeScale;
	ourData.scaledFixedDeltaTime = ourData.timeScale * ourData.fixedDeltaTime;
}



