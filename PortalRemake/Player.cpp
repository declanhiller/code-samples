#include "Player.h"
#include "Game.h"
#include "PlayerMove.h"
#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "PortalGun.h"
#include "PlayerMesh.h"
#include "HealthComponent.h"
#include "HUD.h"
#include "Random.h"
#include "AudioSystem.h"

Player::Player(Game* game)
: Actor(game)
{

	mCamera = new CameraComponent(this);

	mCollision = new CollisionComponent(this);
	mCollision->SetSize(COLLISION_SIZE.x, COLLISION_SIZE.y, COLLISION_SIZE.z);

	mMoveComponent = new PlayerMove(this);

	mHealth = new HealthComponent(this);
	mHealth->SetOnDeath([this] {
		PlayDeathSound();
	});

	mHUD = new HUD(this);

	mDeathSubtitles.push_back("Congratulations! The test is now over.");
	mDeathSubtitles.push_back(
		"Thank you for participating in this Aperture Science computer-aided enrichment activity.");
	mDeathSubtitles.push_back("Goodbye.");
	mDeathSubtitles.push_back("You're not a good person. You know that, right?");
}

void Player::GiveGun()
{
	mHasGun = true;
	mMoveComponent->NotifyGunPickup();
	new PlayerMesh(GetGame());
}

void Player::OnUpdate(float deltaTime)
{
	if (GetHealth()->IsDead() &&
		GetGame()->GetAudio()->GetSoundState(mDeathSoundHandle) == SoundState::Stopped)
	{
		GetGame()->ReloadLevel();
		return;
	}

	if (!HasGun() && GetGame()->GetPortalGun() != nullptr &&
		mCollision->Intersect(GetGame()->GetPortalGun()->GetCollision()))
	{
		GiveGun();
		GetGame()->GetPortalGun()->SetState(ActorState::Destroy);
		GetGame()->SetPortalGun(nullptr);
	}
}

void Player::PlayDeathSound()
{
	int vo = Random::GetIntRange(MIN_DEATH_VO, MAX_DEATH_VO);
	std::string line = "Glados-PlayerDead" + std::to_string(vo) + ".ogg";
	mDeathSoundHandle = GetGame()->GetAudio()->PlaySound(line);
	mHUD->ShowSubtitle(mDeathSubtitles[vo - 1]);
}