#include "VOTrigger.h"
#include "CollisionComponent.h"
#include "Game.h"
#include "Player.h"
#include "AudioSystem.h"
#include "Door.h"
#include "HUD.h"
#include "HealthComponent.h"

VOTrigger::VOTrigger(Game* game)
: Actor(game)
{
	mCollision = new CollisionComponent(this);
	mCollision->SetSize(SIZE, SIZE, SIZE);
}

void VOTrigger::OnUpdate(float deltaTime)
{
	if (!GetGame()->GetPlayer()->GetHealth()->IsDead())
	{
		if (!mTriggered)
		{
			Player* player = GetGame()->GetPlayer();
			if (mCollision->Intersect(player->GetComponent<CollisionComponent>()))
			{
				Trigger();
			}
		}
		else
		{
			if (GetGame()->GetAudio()->GetSoundState(mCurrentPlaying) == SoundState::Stopped)
			{
				PlayNextVO();
			}
		}
	}
	else if (GetGame()->GetAudio()->GetSoundState(mCurrentPlaying) == SoundState::Playing)
	{
		GetGame()->GetAudio()->StopSound(mCurrentPlaying);
	}
}

void VOTrigger::OnProcessInput(const Uint8* keyState, Uint32 mouseButtons,
							   const Vector2& relativeMouse)
{
	if (mTriggered && !mFDownLastFrame && keyState[SDL_SCANCODE_F])
	{
		GetGame()->GetAudio()->StopSound(mCurrentPlaying);
		PlayNextVO();
	}

	mFDownLastFrame = keyState[SDL_SCANCODE_F];
}

void VOTrigger::Trigger()
{

	mTriggered = true;
	mCurrentIndex = -1;
	PlayNextVO();
}

void VOTrigger::PlayNextVO()
{
	mCurrentIndex++;
	HUD* hud = GetGame()->GetPlayer()->GetHUD();

	if (mCurrentIndex >= mSounds.size())
	{
		if (!mDoorName.empty())
		{
			GetGame()->GetDoor(mDoorName)->Open();
		}
		else if (!mNextLevel.empty())
		{
			GetGame()->LoadLevel(mNextLevel);
		}
		hud->ShowSubtitle("");
		SetState(ActorState::Destroy);
		return;
	}

	hud->ShowSubtitle(mSubtitles[mCurrentIndex]);
	mCurrentPlaying = GetGame()->GetAudio()->PlaySound(mSounds[mCurrentIndex]);
}