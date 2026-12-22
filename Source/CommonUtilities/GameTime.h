#pragma once


namespace CommonUtilities
{
	class Timer;
}
class Time
{
	struct TimeData
	{
		float deltaTime = 0;
		float unscaledDeltaTime = 0;
		float totalTime = 0;
		float unscaledTotalTime = 0;
		float timeScale = 1.0f;
		float fixedDeltaTime = 0.f;
		float scaledFixedDeltaTime = 0;
	};
	friend class CommonUtilities::Timer;
	
public:
	static float GetDeltaTime();
	static float GetTotalTime();
	static float GetTimeScale();
	static float GetFixedDeltaTime();

	static void SetTimeScale(float aTimeScale);
	static void SetFixedDeltaTime(float aFixedDeltaTime);
private:
	static TimeData ourData;
};