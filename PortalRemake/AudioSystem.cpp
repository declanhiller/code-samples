#include "AudioSystem.h"
#include "SDL2/SDL.h"
#include "SDL2/SDL_mixer.h"
#include "Game.h"
#include <filesystem>
#include "Actor.h"
#include "Player.h"

SoundHandle SoundHandle::Invalid;

// Create the AudioSystem with specified number of channels
// (Defaults to 8 channels)
AudioSystem::AudioSystem(Game* game, int numChannels)
{
	Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);
	Mix_AllocateChannels(numChannels);
	mChannels.resize(numChannels);
	mGame = game;
}

// Destroy the AudioSystem
AudioSystem::~AudioSystem()
{
	for (const auto& it : mSounds)
	{
		Mix_FreeChunk(it.second);
	}
	mSounds.clear();
	Mix_CloseAudio();
}

// Updates the status of all the active sounds every frame
void AudioSystem::Update(float deltaTime)
{
	for (int i = 0; i < mChannels.size(); i++)
	{
		if (mChannels[i].IsValid() && !Mix_Playing(i))
		{

			Actor* actor = mHandleMap[mChannels[i]].mActor;
			if (actor != nullptr)
			{
				mActorMap[actor].erase(mChannels[i]);
			}
			mHandleMap.erase(mChannels[i]);
			mChannels[i].Reset();
		}
	}

	for (auto it = mHandleMap.begin(); it != mHandleMap.end(); it++)
	{
		if (it->second.mStopOnActorDestroy) // if false we don't want to adjust volume
		{
			int volume = CalculateVolume(it->second.mActor, mGame->GetPlayer());
			Mix_Volume(it->second.mChannel, volume);
		}
	}
}

// Plays the sound with the specified name and loops if looping is true
// Returns the SoundHandle which is used to perform any other actions on the
// sound when active
// NOTE: The soundName is without the "Assets/Sounds/" part of the file
//       For example, pass in "ChompLoop.wav" rather than
//       "Assets/Sounds/ChompLoop.wav".
SoundHandle AudioSystem::PlaySound(const std::string& soundName, bool looping, class Actor* actor,
								   bool stopOnActorRemove, int fadeTimeMS)
{

	Mix_Chunk* audio = GetSound(soundName);
	if (audio == nullptr)
	{
		SDL_Log("[AudioSystem] PlaySound couldn't find sound for %s", soundName.c_str());
		return SoundHandle::Invalid;
	}

	int channel = -1;
	for (int i = 0; i < mChannels.size(); i++)
	{
		if (!mChannels[i].IsValid())
		{
			channel = i;
			break;
		}
	}

	//wasn't able to find channel. let's see if there is an existing audio clip with the same name we can overwrite
	if (channel == -1)
	{
		for (const auto& it : mHandleMap)
		{
			if (it.second.mSoundName == soundName)
			{
				channel = it.second.mChannel;
				SDL_Log("[AudioSystem] PlaySound ran out of channels playing %s! Stopping %s",
						soundName.c_str(), it.second.mSoundName.c_str());
				mHandleMap.erase(it.first);
				break;
			}
		}
	}

	//wasn't able to find an existing playing audio clip with the same name. look for oldest non-looping sound
	if (channel == -1)
	{
		for (const auto& it : mHandleMap)
		{
			if (!it.second.mIsLooping)
			{
				channel = it.second.mChannel;
				SDL_Log("[AudioSystem] PlaySound ran out of channels playing %s! Stopping %s",
						soundName.c_str(), it.second.mSoundName.c_str());
				mHandleMap.erase(it.first);
				break;
			}
		}
	}

	//last resort just replace oldest sound
	if (channel == -1)
	{
		channel = mHandleMap.begin()->second.mChannel;
		SDL_Log("[AudioSystem] PlaySound ran out of channels playing %s! Stopping %s",
				soundName.c_str(), mHandleMap.begin()->second.mSoundName.c_str());
		mHandleMap.erase(mHandleMap.begin());
	}

	mLastHandle++;
	SoundHandle handle = mLastHandle;

	HandleInfo info;
	info.mSoundName = soundName;
	info.mChannel = channel;
	info.mIsLooping = looping;
	info.mIsPaused = false;
	info.mActor = actor;
	info.mStopOnActorDestroy = stopOnActorRemove;

	if (actor != nullptr)
	{
		mActorMap[actor].emplace(handle);
	}

	mHandleMap[handle] = info;
	mChannels[channel] = handle;

	if (fadeTimeMS > 0)
	{
		Mix_FadeInChannel(channel, audio, looping ? -1 : 0, fadeTimeMS);
	}
	else
	{
		Mix_PlayChannel(channel, audio, looping ? -1 : 0);
		int volume = CalculateVolume(actor, mGame->GetPlayer());
		Mix_Volume(channel, volume);
	}

	return handle;
}

void AudioSystem::RemoveActor(Actor* actor)
{
	auto it = mActorMap.find(actor);
	if (mActorMap.find(actor) != mActorMap.end())
	{
		std::set<SoundHandle> handles = mActorMap[actor];
		for (auto it = handles.begin(); it != handles.end(); it++)
		{
			if (mHandleMap.find(*it) != mHandleMap.end())
			{
				mHandleMap[*it].mActor = nullptr;
				int channel = mHandleMap[*it].mChannel;
				if (mHandleMap[*it].mStopOnActorDestroy && Mix_Playing(channel))
				{
					Mix_HaltChannel(channel);
				}
			}
		}
		mActorMap.erase(it);
	}
}

// Stops the sound if it is currently playing
void AudioSystem::StopSound(SoundHandle sound, int fadeTimeMS)
{
	if (mHandleMap.find(sound) == mHandleMap.end())
	{
		SDL_Log("[AudioSystem] StopSound couldn't find handle %s", sound.GetDebugStr());
		return;
	}

	if (fadeTimeMS > 0)
	{
		Mix_FadeOutChannel(mHandleMap[sound].mChannel, fadeTimeMS);
	}
	else
	{
		Mix_HaltChannel(mHandleMap[sound].mChannel);
		mChannels[mHandleMap[sound].mChannel].Reset();
		mHandleMap.erase(sound);
	}
}

// Pauses the sound if it is currently playing
void AudioSystem::PauseSound(SoundHandle sound)
{
	if (mHandleMap.find(sound) == mHandleMap.end())
	{
		SDL_Log("[AudioSystem] PauseSound couldn't find handle %s", sound.GetDebugStr());
		return;
	}

	if (!mHandleMap[sound].mIsPaused)
	{
		Mix_Pause(mHandleMap[sound].mChannel);
		mHandleMap[sound].mIsPaused = true;
	}
}

// Resumes the sound if it is currently paused
void AudioSystem::ResumeSound(SoundHandle sound)
{
	if (mHandleMap.find(sound) == mHandleMap.end())
	{
		SDL_Log("[AudioSystem] ResumeSound couldn't find handle %s", sound.GetDebugStr());
		return;
	}

	if (mHandleMap[sound].mIsPaused)
	{
		Mix_Resume(mHandleMap[sound].mChannel);
		mHandleMap[sound].mIsPaused = false;
	}
}

// Returns the current state of the sound
SoundState AudioSystem::GetSoundState(SoundHandle sound)
{

	if (mHandleMap.find(sound) == mHandleMap.end())
	{
		return SoundState::Stopped;
	}

	return mHandleMap[sound].mIsPaused ? SoundState::Paused : SoundState::Playing;
}

// Stops all sounds on all channels
void AudioSystem::StopAllSounds()
{
	Mix_HaltChannel(-1);
	for (int i = 0; i < mChannels.size(); i++)
	{
		mChannels[i].Reset();
	}
	mHandleMap.clear();
}

// Cache all sounds under Assets/Sounds
void AudioSystem::CacheAllSounds()
{
#ifndef __clang_analyzer__
	std::error_code ec{};
	for (const auto& rootDirEntry : std::filesystem::directory_iterator{"Assets/Sounds", ec})
	{
		std::string extension = rootDirEntry.path().extension().string();
		if (extension == ".ogg" || extension == ".wav")
		{
			std::string fileName = rootDirEntry.path().stem().string();
			fileName += extension;
			CacheSound(fileName);
		}
	}
#endif
}

// Used to preload the sound data of a sound
// NOTE: The soundName is without the "Assets/Sounds/" part of the file
//       For example, pass in "ChompLoop.wav" rather than
//       "Assets/Sounds/ChompLoop.wav".
void AudioSystem::CacheSound(const std::string& soundName)
{
	GetSound(soundName);
}

// If the sound is already loaded, returns Mix_Chunk from the map.
// Otherwise, will attempt to load the file and save it in the map.
// Returns nullptr if sound is not found.
// NOTE: The soundName is without the "Assets/Sounds/" part of the file
//       For example, pass in "ChompLoop.wav" rather than
//       "Assets/Sounds/ChompLoop.wav".
Mix_Chunk* AudioSystem::GetSound(const std::string& soundName)
{
	std::string fileName = "Assets/Sounds/";
	fileName += soundName;

	Mix_Chunk* chunk = nullptr;
	auto iter = mSounds.find(fileName);
	if (iter != mSounds.end())
	{
		chunk = iter->second;
	}
	else
	{
		chunk = Mix_LoadWAV(fileName.c_str());
		if (!chunk)
		{
			SDL_Log("[AudioSystem] Failed to load sound file %s", fileName.c_str());
			return nullptr;
		}

		mSounds.emplace(fileName, chunk);
	}
	return chunk;
}

// Input for debugging purposes
void AudioSystem::ProcessInput(const Uint8* keyState)
{
	// Debugging code that outputs all active sounds on leading edge of period key
	if (keyState[SDL_SCANCODE_PERIOD] && !mLastDebugKey)
	{
		SDL_Log("[AudioSystem] Active Sounds:");
		for (size_t i = 0; i < mChannels.size(); i++)
		{
			if (mChannels[i].IsValid())
			{
				auto iter = mHandleMap.find(mChannels[i]);
				if (iter != mHandleMap.end())
				{
					HandleInfo& hi = iter->second;
					SDL_Log("Channel %d: %s, %s, looping = %d, paused = %d",
							static_cast<unsigned>(i), mChannels[i].GetDebugStr(),
							hi.mSoundName.c_str(), hi.mIsLooping, hi.mIsPaused);
				}
				else
				{
					SDL_Log("Channel %d: %s INVALID", static_cast<unsigned>(i),
							mChannels[i].GetDebugStr());
				}
			}
		}
	}

	mLastDebugKey = keyState[SDL_SCANCODE_PERIOD];
}

int AudioSystem::CalculateVolume(class Actor* actor, class Actor* listener) const
{
	if (actor == nullptr || listener == nullptr)
	{
		return 128;
	}

	float dist = Vector3::Distance(actor->GetWorldPosition(), listener->GetWorldPosition());

	if (dist <= MIN_DISTANCE)
	{
		return 128;
	}
	else if (dist >= MAX_DISTANCE)
	{
		return 0;
	}

	int volume =
		static_cast<int>((1.0f - (dist - MIN_DISTANCE) / (MAX_DISTANCE - MIN_DISTANCE)) * 128.0f);
	return volume;
}
