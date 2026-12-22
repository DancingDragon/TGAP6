#include <Engine.pch.h>
#include "AudioManager.h"
#include <Config/Config.h>
#include <Scene/Animation/AnimationManager.h>
#include <Engine.h>
#define PIXELS_PER_UNIT 5.f

AudioManager::AudioManager()
{

}

AudioManager::~AudioManager()
{
	Engine::animationManager->GetEventManager().RemoveAllEventSubscriptions(this);
}

//AudioManager& AudioManager::Get()
//{
//	static AudioManager instance;
//	return instance;
//}

void AudioManager::Init()
{
	std::string bankDirectory = Config::ResolveDataPath("Fmod_Banks/Desktop").generic_string();

	SoundEngine::Init(bankDirectory);

	SoundEngine::LoadBank("Master.strings.bank", 0);
	SoundEngine::LoadBank("Master.bank", 0);

	myListener = SoundEngine::GetNextFreeListener();
	SoundEngine::OverrideOtherListeners(myListener);

	SoundEngine::SetListenerPosition(myListener, { 0, 0, 0 });

	SoundEngine::LoadBus("bus:/", "Master_Bus");
	SoundEngine::LoadBus("bus:/SFX", "SFX_Bus");
	SoundEngine::LoadBus("bus:/Music", "Music_Bus");

	RegisterFmodEvents();

	myBusIDs.emplace(Bus::Master, "bus:/");
	myBusIDs.emplace(Bus::SFX, "bus:/SFX");
	myBusIDs.emplace(Bus::Music, "bus:/Music");

	myCurrentVolumes.emplace(Bus::Master, 1.f);
	myCurrentVolumes.emplace(Bus::SFX, 1.f);
	myCurrentVolumes.emplace(Bus::Music, 1.f);

	SetVolume(Bus::Master, myCurrentVolumes.at(Bus::Master));
	SetVolume(Bus::SFX, myCurrentVolumes.at(Bus::SFX));
	SetVolume(Bus::Music, myCurrentVolumes.at(Bus::Music));
}

void AudioManager::Update()
{
	SoundEngine::Update();

	std::vector<SFX> eventsToStop;

	for (auto& event : myEventInstances)
	{
		if (!SoundEngine::IsEventPlaying(event.second))
		{
			eventsToStop.push_back(event.first);
		}
	}

	for (SFX sfx : eventsToStop)
	{
		StopLoop(sfx);
	}
}

void AudioManager::SetListenerPosition(const CommonUtilities::Vector3f& aNewListenerPosition)
{
	myListenerTransform[3] = aNewListenerPosition.ToXYZ1();
}

void AudioManager::SetListenerTransform(const CommonUtilities::Matrix4f& aTransform)
{
	myListenerTransform = aTransform;
	SoundEngine::SetListenerPosition(myListener, {0, 0, 0 });

	for (auto& entry : myEventPositions)
	{
		UpdateEventLocation(entry.first, entry.second);
	}
}

void AudioManager::UpdateEventLocation(SFX aSfx, const CommonUtilities::Vector3f& aWorldPosition)
{
	if (!IsPlaying(aSfx))
	{
		return;
	}

	if (myEventPositions.find(aSfx) != myEventPositions.end())
	{
		myEventPositions.at(aSfx) = aWorldPosition;
	}

	CommonUtilities::Vector3f positionInListenerSpace = (aWorldPosition.ToXYZ1() * myListenerTransform.GetFastInverse()).ToXYZ();
	CommonUtilities::Vector3f positionInUnits = -(positionInListenerSpace / PIXELS_PER_UNIT);

	SoundEngine::SetEvent3DParameters(myEventInstances.at(aSfx), { positionInUnits.x, positionInUnits.y, positionInUnits.z });
}

void AudioManager::PlayOneShot(SFX aSfx)
{
	SoundEngine::PlayEventOneShot(int(aSfx));
}

void AudioManager::PlayLoop(SFX aSfx)
{
	if (myEventInstances.find(aSfx) == myEventInstances.end())
	{
		myEventInstances.emplace(aSfx, SoundEngine::CreateEventInstance(int(aSfx)));

		SoundEngine::PlayEvent(myEventInstances.at(aSfx));
	}
}

void AudioManager::PlayEventAtLocation(SFX aSfx, const CommonUtilities::Vector3f& aWorldPosition)
{
	CommonUtilities::Vector3f positionInListenerSpace = (aWorldPosition.ToXYZ1() * myListenerTransform.GetFastInverse()).ToXYZ();
	CommonUtilities::Vector3f positionInUnits = -(positionInListenerSpace / PIXELS_PER_UNIT);

	if (myEventPositions.find(aSfx) == myEventPositions.end())
	{
		myEventPositions.emplace(aSfx, aWorldPosition);
	}
	else
	{
		myEventPositions.at(aSfx) = aWorldPosition;
	}

	if (myEventInstances.find(aSfx) == myEventInstances.end())
	{
		myEventInstances.emplace(aSfx, SoundEngine::CreateEventInstance(int(aSfx)));
		SoundEngine::PlayEventAtLocation(myEventInstances.at(aSfx), { positionInUnits.x, positionInUnits.y, positionInUnits.z });
	}
}

void AudioManager::StopLoop(SFX aSfx)
{
	if (myEventInstances.size() <= 0)
		return;

	if (myEventInstances.find(aSfx) == myEventInstances.end())
	{
		return;
	}
	SoundEngine::StopEvent(myEventInstances.at(aSfx), false);
	myEventInstances.erase(aSfx);

	if (myEventPositions.find(aSfx) != myEventPositions.end())
	{
		myEventPositions.erase(aSfx);
	}
}

void AudioManager::StopAllLoops()
{
	if (myEventInstances.size() <= 0)
		return;

	for (const auto& event : myEventInstances)
	{
		SoundEngine::StopEvent(myEventInstances.at(event.first), false);
	}
	myEventInstances.clear();
	myEventPositions.clear();
}

void AudioManager::SetParameter(SFX aSfx, const std::string& aParamName, float aParamValue)
{
	if (myEventInstances.find(aSfx) != myEventInstances.end())
	{
		SoundEngine::SetEventParameter(myEventInstances.at(aSfx), aParamName, aParamValue);
	}
}

void AudioManager::SetGlobalParameter(const std::string& aParamName, float aParamValue)
{
	SoundEngine::SetGlobalParameter(aParamName, aParamValue);
}

void AudioManager::SetVolume(Bus aBus, float aPercentage)
{
	switch (aBus)
	{
	case Bus::Master:
		SoundEngine::SetBusVolume("Master_Bus", aPercentage);
		myCurrentVolumes.at(aBus) = aPercentage;
		break;
	case Bus::Music:
		SoundEngine::SetBusVolume("Music_Bus", aPercentage);
		myCurrentVolumes.at(aBus) = aPercentage;
		break;
	case Bus::SFX:
		SoundEngine::SetBusVolume("SFX_Bus", aPercentage);
		myCurrentVolumes.at(aBus) = aPercentage;
		break;
	default:
		break;
	}
}

float AudioManager::GetVolume(Bus aBus)
{
	return myCurrentVolumes.at(aBus);
}

bool AudioManager::IsPlaying(SFX aSfx)
{
	return myEventInstances.find(aSfx) != myEventInstances.end();
}

inline void AudioManager::RegisterFmodEvents()
{
	SoundEngine::RegisterEvent("event:/Test", static_cast<int>(SFX::TEST_MUSIC));
	SoundEngine::RegisterEvent("event:/Music/Diorama_music", static_cast<int>(SFX::MUSIC_Diorama));
	SoundEngine::RegisterEvent("event:/AMB/Diorama_AMB", static_cast<int>(SFX::AMB_Diorama));

	SoundEngine::RegisterEvent("event:/SFX/Player/Footstep", static_cast<int>(SFX::Player_Footstep));
	SoundEngine::RegisterEvent("event:/SFX/Player/Melee_A_hit", static_cast<int>(SFX::Player_MeleeA_Hit));
	SoundEngine::RegisterEvent("event:/SFX/Player/Melee_A_throw", static_cast<int>(SFX::Player_MeleeA_Throw));
	SoundEngine::RegisterEvent("event:/SFX/Player/Melee_B_hit", static_cast<int>(SFX::Player_MeleeB_Hit));
	SoundEngine::RegisterEvent("event:/SFX/Player/Melee_B_throw", static_cast<int>(SFX::Player_MeleeB_Throw));
}
