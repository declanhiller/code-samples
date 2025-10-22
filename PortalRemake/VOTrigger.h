#pragma once
#include "Actor.h"
#include <string>
#include <vector>
#include "AudioSystem.h"

class VOTrigger : public Actor
{
public:
	VOTrigger(Game* game);

	void SetDoorName(std::string doorName) { mDoorName = doorName; }
	void SetNextLevelName(std::string levelName) { mNextLevel = levelName; }
	void SetSounds(std::vector<std::string> sounds) { mSounds = sounds; }
	void SetSubtitles(std::vector<std::string> subtitles) { mSubtitles = subtitles; }

protected:
	void OnUpdate(float deltaTime) override;

	void OnProcessInput(const Uint8* keyState, Uint32 mouseButtons,
						const Vector2& relativeMouse) override;

private:
	const float SIZE = 1.0f;

	std::string mDoorName;
	std::string mNextLevel;
	std::vector<std::string> mSounds;
	std::vector<std::string> mSubtitles;

	bool mTriggered = false;

	class CollisionComponent* mCollision;

	void Trigger();

	void PlayNextVO();

	size_t mCurrentIndex = 0;

	SoundHandle mCurrentPlaying;

	bool mFDownLastFrame = false;
};