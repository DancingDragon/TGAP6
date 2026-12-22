#pragma once
#include <ThirdParty/Fmod/SoundEngine.h>
#include <unordered_map>
#include <Vector.hpp>
#include <Matrix.hpp>

enum class SFX
{
	None,
	TEST_MUSIC,
	MUSIC_Diorama,
	AMB_Diorama,
	Player_Footstep,
	Player_MeleeA_Throw,
	Player_MeleeA_Hit,
	Player_MeleeB_Throw,
	Player_MeleeB_Hit
};

enum class Bus
{
	Music,
	SFX,
	Master,

	Count
};

class AudioManager
{
public:
	AudioManager(); //Public konstruktor??? Sånt här hade vi inte på den gamla goda singleton-tiden!
	~AudioManager();
	AudioManager(const AudioManager&) = delete;
	AudioManager(AudioManager&&) = delete;
	AudioManager& operator=(const AudioManager&) = delete;
	AudioManager& operator=(AudioManager&&) = delete;

	//static AudioManager& Get(); <- Kvarleva från den gamla goda singleton-tiden

	void Init();
	void Update();

	void PlayOneShot(SFX aSfx);
	void PlayLoop(SFX aSfx);

	void StopLoop(SFX aSfx);
	void StopAllLoops();

	void SetParameter(SFX aSfx, const std::string& aParamName, float aParamValue);
	void SetGlobalParameter(const std::string& aParamName, float aParamValue);

	void SetVolume(Bus aBus, float aPercentage);
	float GetVolume(Bus aBus);

	bool IsPlaying(SFX aSfx);

	//3D stuff
	void SetListenerPosition(const CommonUtilities::Vector3f& aNewListenerPosition);
	void SetListenerTransform(const CommonUtilities::Matrix4f& aTransform);
	void UpdateEventLocation(SFX aSfx, const CommonUtilities::Vector3f& aWorldPosition);
	void PlayEventAtLocation(SFX aSfx, const CommonUtilities::Vector3f& aWorldPosition);

private:
	void RegisterFmodEvents();
	std::unordered_map<SFX, SoundEventInstanceHandle> myEventInstances;
	std::unordered_map<SFX, CommonUtilities::Vector3f> myEventPositions;
	std::unordered_map<Bus, std::string> myBusIDs;
	std::unordered_map<Bus, float> myCurrentVolumes;

	SoundEngine::ListenerHandle myListener;
	CommonUtilities::Matrix4f myListenerTransform;
};