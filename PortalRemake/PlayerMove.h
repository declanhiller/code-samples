#pragma once
#include "Math.h"
#include "AudioSystem.h"
#include "MoveComponent.h"
#include "CollisionComponent.h"

enum MoveState
{
	OnGround,
	Jump,
	Falling
};

class PlayerMove : public MoveComponent
{
public:
	PlayerMove(Actor* owner);
	~PlayerMove();

	void Update(float deltaTime) override;

	void ProcessInput(const Uint8* keyState, Uint32 mouseButtons,
					  const Vector2& relativeMouse) override;

	void NotifyGunPickup();

	const Vector3& GetVelocity() const { return mVelocity; }
	const Vector3& GetAcceleration() const { return mAcceleration; }

	void ResetPlayer();

private:
	void PhysicsUpdate(float deltaTime);
	void AddForce(const Vector3& force);

	void FixXYVelocity();

	void SetState(MoveState newState);

	void UpdateOnGround(float deltaTime);
	void UpdateJump(float deltaTime);
	void UpdateFalling(float deltaTime);

	CollSide FixCollision(CollisionComponent* self, CollisionComponent* collider);

	void CreatePortal(bool isBlue);
	void HandlePreviousPortal(bool isBlue);

	bool UpdatePortalTeleport(float deltaTime);
	void CalculateTeleport(class Portal* inPortal, class Portal* exitPortal);

	void TickSound();

	const float MOVE_SPEED = 700.0f;
	const float MAX_SPEED = 400.0f;
	const float ROTATION_MULTIPLIER = 500.0f;
	const float ROTATION_SPEED = Math::Pi * 10.0f;

	const float BRAKING_FACTOR = 0.9f;

	const float GRAVITY_CONSTANT = 980.0f;

	Vector3 mVelocity;
	Vector3 mAcceleration;
	Vector3 mPendingForces;
	Vector3 mGravity;
	Vector3 mJumpForce = Vector3(0.0f, 0.0f, 35000.0f);

	float mMass = 1.0f;

	const float TELEPORT_BUFFER = 0.2f;
	float mTeleportBufferTimer = 0.0f;

	class CameraComponent* mCamera;

	CollisionComponent* mCollider;

	MoveState mCurrentState;

	bool mSpaceDownLastFrame;

	class Crosshair* mCrosshair = nullptr;

	bool mLeftDownLastFrame;
	bool mRightDownLastFrame;
	bool mRDownLastFrame;

	const float FIRE_DISTANCE = 1000.0f;

	const float TERMINAL_Z_VELOCITY = -1000.0f;

	const float MIN_TELEPORT_VELOCITY = 350.0f;
	const float TELEPORT_PEN_DISTANCE = 50.0f;

	bool mFallingDueToTeleport = false;

	const float KILL_Z = -750.0f;

	SoundHandle mFootstepHandle;
	const float FOOTSTEP_TRIGGER_SPEED = 50.0f;
};