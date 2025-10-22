#pragma once
#include "Actor.h"
#include <vector>
#include <string>
#include "AudioSystem.h"

class CollisionComponent;

class Player : public Actor
{
public:
	Player(Game* game);

	bool HasGun() const { return mHasGun; }

	void GiveGun();

	const Vector3& GetInitialPosition() const { return mInitialPos; }
	void SetInitialPosition(Vector3 position) { mInitialPos = position; }
	class CameraComponent* GetCamera() const { return mCamera; }

	class HUD* GetHUD() const { return mHUD; }

	class HealthComponent* GetHealth() const { return mHealth; }

protected:
	void OnUpdate(float deltaTime) override;

private:
	const Vector3 COLLISION_SIZE = Vector3(50, 100, 50);

	bool mHasGun = false;

	CollisionComponent* mCollision;

	class PlayerMove* mMoveComponent;

	class CameraComponent* mCamera;

	Vector3 mInitialPos;

	class HUD* mHUD;

	class HealthComponent* mHealth;

	const float MIN_DEATH_VO = 1;
	const float MAX_DEATH_VO = 4;
	std::vector<std::string> mDeathSubtitles;
	SoundHandle mDeathSoundHandle;

	void PlayDeathSound();
};