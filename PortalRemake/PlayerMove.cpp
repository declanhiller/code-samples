#include "PlayerMove.h"
#include "Game.h"
#include "Actor.h"
#include "CollisionComponent.h"
#include "CameraComponent.h"
#include "Crosshair.h"
#include "SegmentCast.h"
#include "Renderer.h"
#include "Block.h"
#include "Portal.h"
#include "Player.h"
#include "Prop.h"
#include "HealthComponent.h"

PlayerMove::PlayerMove(Actor* owner)
: MoveComponent(owner)
, mSpaceDownLastFrame(false)
, mLeftDownLastFrame(false)
, mRightDownLastFrame(false)
, mRDownLastFrame(false)
{
	mCamera = owner->GetComponent<CameraComponent>();
	mCollider = owner->GetComponent<CollisionComponent>();
	mCurrentState = MoveState::OnGround;
	SetState(MoveState::OnGround);

	mGravity = Vector3(0.0f, 0.0f, -GRAVITY_CONSTANT);

	mFootstepHandle = GetGame()->GetAudio()->PlaySound("FootstepLoop.ogg", true);
	GetGame()->GetAudio()->PauseSound(mFootstepHandle);
}

PlayerMove::~PlayerMove()
{
	GetGame()->GetAudio()->StopSound(mFootstepHandle);
}

void PlayerMove::Update(float deltaTime)
{
	if (GetGame()->GetPlayer()->GetHealth()->IsDead())
	{
		return;
	}
	switch (mCurrentState)
	{
	case MoveState::OnGround:
		UpdateOnGround(deltaTime);
		break;
	case MoveState::Jump:
		UpdateJump(deltaTime);
		break;
	case MoveState::Falling:
		UpdateFalling(deltaTime);
		break;
	}

	if (mOwner->GetPosition().z <= KILL_Z)
	{
		GetOwner()->GetComponent<HealthComponent>()->TakeDamage(Math::Infinity,
																GetOwner()->GetPosition());
	}

	TickSound();
}

void PlayerMove::TickSound()
{
	AudioSystem* audio = GetGame()->GetAudio();
	if (mCurrentState == MoveState::OnGround && mVelocity.Length() > FOOTSTEP_TRIGGER_SPEED)
	{
		audio->ResumeSound(mFootstepHandle);
	}
	else
	{
		audio->PauseSound(mFootstepHandle);
	}
}

void PlayerMove::ProcessInput(const Uint8* keyState, Uint32 mouseButtons,
							  const Vector2& relativeMouse)
{
	if (GetGame()->GetPlayer()->GetHealth()->IsDead())
	{
		return;
	}
	if (keyState[SDL_SCANCODE_W])
	{
		AddForce(GetOwner()->GetForwardVector() * MOVE_SPEED);
	}
	if (keyState[SDL_SCANCODE_S])
	{
		AddForce(GetOwner()->GetForwardVector() * -MOVE_SPEED);
	}

	if (keyState[SDL_SCANCODE_D])
	{
		AddForce(GetOwner()->GetRightVector() * MOVE_SPEED);
	}
	if (keyState[SDL_SCANCODE_A])
	{
		AddForce(GetOwner()->GetRightVector() * -MOVE_SPEED);
	}

	float angularSpeed = relativeMouse.x / ROTATION_MULTIPLIER * ROTATION_SPEED;
	SetAngularSpeed(angularSpeed);

	float pitchSpeed = relativeMouse.y / ROTATION_MULTIPLIER * ROTATION_SPEED;
	mCamera->SetPitchSpeed(pitchSpeed);

	AudioSystem* audio = GetGame()->GetAudio();

	if (!mSpaceDownLastFrame && keyState[SDL_SCANCODE_SPACE])
	{
		audio->PlaySound("Jump.ogg");
		AddForce(mJumpForce);
		SetState(MoveState::Jump);
	}

	if (!mLeftDownLastFrame && mouseButtons & SDL_BUTTON(SDL_BUTTON_LEFT) &&
		GetGame()->GetPlayer()->HasGun())
	{
		CreatePortal(true);
	}

	if (!mRightDownLastFrame && mouseButtons & SDL_BUTTON(SDL_BUTTON_RIGHT) &&
		GetGame()->GetPlayer()->HasGun())
	{
		CreatePortal(false);
	}

	if (!mRDownLastFrame && keyState[SDL_SCANCODE_R])
	{
		bool destroyedOne = false;
		if (GetGame()->GetBluePortal() != nullptr)
		{
			GetGame()->GetBluePortal()->SetState(ActorState::Destroy);
			destroyedOne = true;
		}
		if (GetGame()->GetOrangePortal() != nullptr)
		{
			GetGame()->GetOrangePortal()->SetState(ActorState::Destroy);
			destroyedOne = true;
		}
		if (destroyedOne)
		{
			audio->PlaySound("PortalClose.ogg");
		}
		GetGame()->SetBluePortal(nullptr);
		GetGame()->SetOrangePortal(nullptr);
		mCrosshair->SetState(CrosshairState::Default);
	}

	mSpaceDownLastFrame = keyState[SDL_SCANCODE_SPACE];
	mLeftDownLastFrame = mouseButtons & SDL_BUTTON(SDL_BUTTON_LEFT);
	mRightDownLastFrame = mouseButtons & SDL_BUTTON(SDL_BUTTON_RIGHT);
	mRDownLastFrame = keyState[SDL_SCANCODE_R];
}

void PlayerMove::PhysicsUpdate(float deltaTime)
{
	// SDL_Log("%f", mPendingForces.y);
	mAcceleration = mPendingForces * (1.0f / mMass);
	mVelocity += mAcceleration * deltaTime;
	FixXYVelocity();
	if (mVelocity.z < TERMINAL_Z_VELOCITY)
	{
		mVelocity.z = TERMINAL_Z_VELOCITY;
	}
	Vector3 newPosition = GetOwner()->GetPosition() + mVelocity * deltaTime;
	GetOwner()->SetPosition(newPosition);

	float nextRotation = mOwner->GetRotation() + GetAngularSpeed() * deltaTime;
	//apply rotation
	mOwner->SetRotation(nextRotation);

	mPendingForces = Vector3::Zero;
}

void PlayerMove::AddForce(const Vector3& force)
{
	mPendingForces += force;
}

void PlayerMove::FixXYVelocity()
{
	Vector2 xyVelocity = Vector2(mVelocity.x, mVelocity.y);
	if (xyVelocity.Length() > MAX_SPEED && !mFallingDueToTeleport)
	{
		xyVelocity.Normalize();
		xyVelocity *= MAX_SPEED;
	}

	if (mCurrentState == OnGround)
	{
		// SDL_Log("Acceleration: %f, Velocity: %f", mAcceleration.y, xyVelocity.y);
		// bool shouldBrake = ((0 > mAcceleration.y) != (0 > xyVelocity.y));
		// SDL_Log("Should brake: %d", shouldBrake);
		if (Math::NearlyZero(mAcceleration.x) || ((0 > mAcceleration.x) != (0 > xyVelocity.x)))
		{
			xyVelocity.x *= BRAKING_FACTOR;
		}

		if (Math::NearlyZero(mAcceleration.y) || ((0 > mAcceleration.y) != (0 > xyVelocity.y)))
		{
			xyVelocity.y *= BRAKING_FACTOR;
		}
	}

	mVelocity.x = xyVelocity.x;
	mVelocity.y = xyVelocity.y;
}

void PlayerMove::SetState(MoveState newState)
{
	mCurrentState = newState;
}

void PlayerMove::UpdateOnGround(float deltaTime)
{
	PhysicsUpdate(deltaTime);

	if (UpdatePortalTeleport(deltaTime))
	{
		return;
	}

	const std::vector<Actor*>& colliders = GetGame()->GetColliders();
	bool isOnGround = false;
	for (size_t i = 0; i < colliders.size(); i++)
	{
		CollSide side = FixCollision(mCollider, colliders[i]->GetComponent<CollisionComponent>());
		if (side == CollSide::Top)
		{
			isOnGround = true;
		}
	}

	if (!isOnGround)
	{
		SetState(MoveState::Falling);
	}
}

void PlayerMove::UpdateJump(float deltaTime)
{
	AddForce(mGravity);
	PhysicsUpdate(deltaTime);
	if (UpdatePortalTeleport(deltaTime))
	{
		return;
	}
	const std::vector<Actor*>& colliders = GetGame()->GetColliders();
	for (size_t i = 0; i < colliders.size(); i++)
	{
		CollSide side = FixCollision(mCollider, colliders[i]->GetComponent<CollisionComponent>());
		if (side == CollSide::Bottom)
		{
			mVelocity.z = 0.0f;
		}
	}

	if (mVelocity.z <= 0.0f)
	{
		SetState(MoveState::Falling);
	}
}

void PlayerMove::UpdateFalling(float deltaTime)
{
	AddForce(mGravity);
	PhysicsUpdate(deltaTime);
	if (UpdatePortalTeleport(deltaTime))
	{
		return;
	}
	const std::vector<Actor*>& colliders = GetGame()->GetColliders();
	bool landed = false;
	for (size_t i = 0; i < colliders.size(); i++)
	{
		CollSide side = FixCollision(mCollider, colliders[i]->GetComponent<CollisionComponent>());
		if (side == CollSide::Top && mVelocity.z <= 0.0f)
		{
			landed = true;
		}
	}

	if (landed)
	{
		mVelocity.z = 0.0f;
		SetState(MoveState::OnGround);
		mFallingDueToTeleport = false;
		GetGame()->GetAudio()->PlaySound("Land.ogg");
	}
}

CollSide PlayerMove::FixCollision(CollisionComponent* self, CollisionComponent* collider)
{
	Vector3 offset;
	CollSide side = self->GetMinOverlap(collider, offset);
	if (side != CollSide::None)
	{
		mOwner->SetPosition(mOwner->GetPosition() + offset);
	}
	return side;
}

void PlayerMove::NotifyGunPickup()
{
	mCrosshair = new Crosshair(GetOwner());
}

void PlayerMove::CreatePortal(bool isBlue)
{

	AudioSystem* audio = GetGame()->GetAudio();

	Vector3 nearPoint = GetGame()->GetRenderer()->Unproject(Vector3::Zero);
	Vector3 farPoint = GetGame()->GetRenderer()->Unproject(Vector3::UnitZ);
	Vector3 direction = farPoint - nearPoint;
	direction.Normalize();
	LineSegment segment(nearPoint, nearPoint + direction * FIRE_DISTANCE);
	CastInfo info;

	if (SegmentCast(GetGame()->GetColliders(), segment, info))
	{
		Block* block = dynamic_cast<Block*>(info.mActor);
		if (block != nullptr)
		{
			HandlePreviousPortal(isBlue);
			Portal* portal = new Portal(GetGame(), isBlue);
			portal->SetPosition(info.mPoint);
			isBlue ? GetGame()->SetBluePortal(portal) : GetGame()->SetOrangePortal(portal);
			Quaternion quat;
			float dot = Vector3::Dot(Vector3::UnitX, info.mNormal);
			if (dot == 1.0f)
			{
				quat = Quaternion::Identity;
			}
			else if (dot == -1.0f)
			{
				quat = Quaternion(Vector3::UnitZ, Math::Pi);
			}
			else
			{
				Vector3 axisOfRotation = Vector3::Cross(Vector3::UnitX, info.mNormal);
				quat = Quaternion(axisOfRotation,
								  Math::Acos(Vector3::Dot(Vector3::UnitX, info.mNormal)));
			}
			portal->SetQuat(quat);
			portal->Update(0.0f);
			portal->SetCollision(info.mNormal);

			if (isBlue)
			{
				mCrosshair->SetState(GetGame()->GetOrangePortal() != nullptr
										 ? CrosshairState::BothFill
										 : CrosshairState::BlueFill);
				audio->PlaySound("PortalShootBlue.ogg");
			}
			else
			{
				mCrosshair->SetState(GetGame()->GetBluePortal() != nullptr
										 ? CrosshairState::BothFill
										 : CrosshairState::BlueFill);
				audio->PlaySound("PortalShootOrange.ogg");
			}
		}
		else
		{
			audio->PlaySound("PortalFail.ogg");
			SDL_Log("Didn't hit something useful");
		}
	}
	else
	{
		audio->PlaySound("PortalFail.ogg");
	}
}

void PlayerMove::HandlePreviousPortal(bool isBlue)
{
	if (isBlue && GetGame()->GetBluePortal() != nullptr)
	{
		GetGame()->GetBluePortal()->SetState(ActorState::Destroy);
		GetGame()->SetBluePortal(nullptr);
	}
	else if (!isBlue && GetGame()->GetOrangePortal() != nullptr)
	{
		GetGame()->GetOrangePortal()->SetState(ActorState::Destroy);
		GetGame()->SetOrangePortal(nullptr);
	}
}

void PlayerMove::ResetPlayer()
{
	GetOwner()->SetPosition(GetGame()->GetPlayer()->GetInitialPosition());
	GetOwner()->SetRotation(0.0f);
	GetOwner()->GetComponent<CameraComponent>()->ResetCamera();
	mVelocity = Vector3::Zero;
	mAcceleration = Vector3::Zero;
}

bool PlayerMove::UpdatePortalTeleport(float deltaTime)
{
	mTeleportBufferTimer -= deltaTime;
	if (mTeleportBufferTimer > 0)
	{
		return false;
	}
	Portal* bluePortal = GetGame()->GetBluePortal();
	Portal* orangePortal = GetGame()->GetOrangePortal();
	if (bluePortal && orangePortal)
	{
		Portal* collidedWithPortal = nullptr;
		Portal* exitPortal = nullptr;
		if (mCollider->Intersect(bluePortal->GetCollision()))
		{
			collidedWithPortal = bluePortal;
			exitPortal = orangePortal;
		}
		else if (mCollider->Intersect(orangePortal->GetCollision()))
		{
			collidedWithPortal = orangePortal;
			exitPortal = bluePortal;
		}

		if (collidedWithPortal != nullptr)
		{
			GetGame()->GetAudio()->PlaySound("PortalTeleport.ogg");
			CalculateTeleport(collidedWithPortal, exitPortal);
			mTeleportBufferTimer = TELEPORT_BUFFER;
			return true;
		}
	}
	return false;
}

void PlayerMove::CalculateTeleport(Portal* inPortal, Portal* exitPortal)
{
	Vector3 newForwardFacing;
	Vector3 newVelocityDirection;
	Vector3 newPosition;

	if (Math::Abs(exitPortal->GetQuatForward().z) <= 0.0f)
	{
		if (Math::Abs(inPortal->GetQuatForward().z) > 0.0f)
		{
			newForwardFacing = exitPortal->GetQuatForward();
		}
		else
		{
			newForwardFacing = inPortal->GetPortalOutVector(mOwner->GetForwardVector(), exitPortal,
															0.0f);
		}

		float rotation = 0.0f;
		float dot = Vector3::Dot(Vector3::UnitX, newForwardFacing);
		if (dot == 1.0f)
		{
			rotation = 0.0f;
		}
		else if (dot == -1.0f)
		{
			rotation = Math::Pi;
		}
		else
		{
			Vector3 axis = Vector3::Cross(Vector3::UnitX, newForwardFacing);
			float sign = 0.0f;
			if (axis.z > 0)
			{
				sign = 1.0f;
			}
			else
			{
				sign = -1.0f;
			}
			rotation = Math::Acos(dot) * sign;
		}

		mOwner->SetRotation(rotation);
	}

	if (Math::Abs(inPortal->GetQuatForward().z) > 0.0f ||
		Math::Abs(exitPortal->GetQuatForward().z) > 0.0f)
	{
		newVelocityDirection = exitPortal->GetQuatForward();
		newPosition = exitPortal->GetPosition();
	}
	else
	{
		Vector3 tempVel = mVelocity;
		tempVel.Normalize();
		newVelocityDirection = inPortal->GetPortalOutVector(tempVel, exitPortal, 0.0f);
		newPosition = inPortal->GetPortalOutVector(mOwner->GetPosition(), exitPortal, 1.0f);
	}

	float length = Math::Max(MIN_TELEPORT_VELOCITY, 1.5f * mVelocity.Length());
	mVelocity = newVelocityDirection * length;

	mOwner->SetPosition(newPosition + exitPortal->GetQuatForward() * TELEPORT_PEN_DISTANCE);

	SetState(MoveState::Falling);

	mFallingDueToTeleport = true;
}