#pragma once
#include "Actor.h"
#include <string>
#include <unordered_map>
#include "AudioSystem.h"

enum class TurretState
{
	Idle,
	Search,
	Priming,
	Firing,
	Falling,
	Dead
};

class TurretHead : public Actor
{
public:
	TurretHead(Game* game, Actor* parent);

	void ChangeState(TurretState newState);

	void Die();

	void TakeDamage();

protected:
	void OnUpdate(float deltaTime) override;

private:
	const float SCALE = 0.75f;
	const Vector3 POSITION = Vector3(0.0f, 0.0f, 18.75f);
	const Vector3 LASER_POSITION = Vector3(0.0f, 0.0f, 10.0f);

	Actor* mLaserActor;
	class LaserComponent* mLaserComponent;

	TurretState mState = TurretState::Idle;
	float mStateTimer = 0.0f;

	void UpdateIdleState(float deltaTime);
	void UpdateSearchState(float deltaTime);
	void UpdatePrimingState(float deltaTime);
	void UpdateFiringState(float deltaTime);
	void UpdateFallingState(float deltaTime);
	void UpdateDeadState(float deltaTime);

	void UpdateTarget();
	Actor* mFocusedActor = nullptr;

	Quaternion CalcRandRotationInCone();

	const float PRIMING_TIME = 1.5f;

	const float SIDE_DIST = 75.0f;
	const float UP_DIST = 25.0f;
	const float FORWARD_DIST = 200.0;
	const float ROTATION_TIME = 0.5f;
	const float SEARCH_TIME = 5.0f;

	Quaternion mCurrentSearchRotationTarget;
	bool mGoingToTarget = false;
	float mInterpTimer = 0.0f;
	bool mHasEnteredSearch = false;

	Vector3 mFallVelocity;
	bool CheckForTeleport();
	float mTeleportCooldown = 0.0f;
	const float TELEPORT_BUFFER_TIME = 0.25f;
	const float TELEPORT_STRENGTH = 250.0f;
	const float GRAVITY = -980.0f;
	const float TERMINAL_VELOCITY = 800.0f;

	const float GROUND_OFFSET = 15.0f;

	const float DAMAGE = 2.5f;
	const float FIRERATE = 0.05f;
	float mFireRateTimer = 0.0f;

	std::unordered_map<TurretState, std::string> mSoundMap;

	SoundHandle mVOHandle;
};