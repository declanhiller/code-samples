#include "TurretHead.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "LaserComponent.h"
#include "HealthComponent.h"
#include "Random.h"
#include "Portal.h"
#include "CollisionComponent.h"
#include "TurretBase.h"
#include "AudioSystem.h"

TurretHead::TurretHead(Game* game, Actor* parent)
: Actor(game, parent)
{
	SetScale(SCALE);
	SetPosition(POSITION);

	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/TurretHead.gpmesh"));

	mLaserActor = new Actor(game, this);
	mLaserActor->SetPosition(LASER_POSITION);
	mLaserComponent = new LaserComponent(mLaserActor);
	mLaserComponent->SetIgnoreActor(mParent);

	mSoundMap[TurretState::Idle] = "TurretIdle.ogg";
	mSoundMap[TurretState::Search] = "TurretSearch.ogg";
	mSoundMap[TurretState::Priming] = "TurretPriming.ogg";
	mSoundMap[TurretState::Firing] = "TurretFiring.ogg";
	mSoundMap[TurretState::Falling] = "TurretFalling.ogg";
	mSoundMap[TurretState::Dead] = "TurretDead.ogg";
}
void TurretHead::ChangeState(TurretState newState)
{
	if (mState != newState)
	{
		AudioSystem* audio = GetGame()->GetAudio();
		if (audio->GetSoundState(mVOHandle) == SoundState::Playing)
		{
			audio->PauseSound(mVOHandle);
		}

		mVOHandle = audio->PlaySound(mSoundMap[newState], false, this);
	}
	mState = newState;
	mStateTimer = 0.0f;

	if (mState == TurretState::Search && !mHasEnteredSearch)
	{
		mCurrentSearchRotationTarget = CalcRandRotationInCone();
		mGoingToTarget = true;
		mInterpTimer = 0.0f;
		mHasEnteredSearch = true;
	}
	else if (mState == TurretState::Firing)
	{
		mFireRateTimer = 0.0f;
	}
}

void TurretHead::OnUpdate(float deltaTime)
{
	if (mTeleportCooldown > 0)
	{
		mTeleportCooldown -= deltaTime;
	}
	mStateTimer += deltaTime;
	switch (mState)
	{
	case TurretState::Idle:
		UpdateIdleState(deltaTime);
		break;
	case TurretState::Search:
		UpdateSearchState(deltaTime);
		break;
	case TurretState::Priming:
		UpdatePrimingState(deltaTime);
		break;
	case TurretState::Firing:
		UpdateFiringState(deltaTime);
		break;
	case TurretState::Falling:
		UpdateFallingState(deltaTime);
		break;
	case TurretState::Dead:
		UpdateDeadState(deltaTime);
		break;
	}
}

void TurretHead::UpdateIdleState(float deltaTime)
{
	if (CheckForTeleport())
	{
		ChangeState(TurretState::Falling);
		return;
	}

	UpdateTarget();
	if (mFocusedActor != nullptr)
	{
		ChangeState(TurretState::Priming);
	}
}

void TurretHead::UpdateSearchState(float deltaTime)
{
	if (CheckForTeleport())
	{
		ChangeState(TurretState::Falling);
		return;
	}

	UpdateTarget();
	if (mFocusedActor != nullptr)
	{
		ChangeState(TurretState::Priming);
		return;
	}

	mInterpTimer += deltaTime;

	Quaternion from = mGoingToTarget ? Quaternion::Identity : mCurrentSearchRotationTarget;
	Quaternion target = mGoingToTarget ? mCurrentSearchRotationTarget : Quaternion::Identity;

	Quaternion current = Quaternion::Slerp(from, target, mInterpTimer / ROTATION_TIME);
	SetQuat(current);

	if (mInterpTimer >= ROTATION_TIME)
	{
		if (!mGoingToTarget)
		{
			mCurrentSearchRotationTarget = CalcRandRotationInCone();

			if (mStateTimer >= SEARCH_TIME)
			{
				ChangeState(TurretState::Idle);
			}
		}

		mGoingToTarget = !mGoingToTarget;
		mInterpTimer = 0.0f;
	}
}

void TurretHead::UpdatePrimingState(float deltaTime)
{
	if (CheckForTeleport())
	{
		ChangeState(TurretState::Falling);
		return;
	}

	if (mLaserComponent->GetLastHitActor() != mFocusedActor)
	{
		mFocusedActor = nullptr;
		ChangeState(TurretState::Search);
	}
	else if (mStateTimer >= PRIMING_TIME)
	{
		ChangeState(TurretState::Firing);
	}
}

void TurretHead::UpdateFiringState(float deltaTime)
{
	if (CheckForTeleport())
	{
		ChangeState(TurretState::Falling);
		return;
	}

	if (mLaserComponent->GetLastHitActor() != mFocusedActor)
	{
		ChangeState(TurretState::Search);
		return;
	}

	mFireRateTimer += deltaTime;
	if (mFireRateTimer >= FIRERATE)
	{
		GetGame()->GetAudio()->PlaySound("Bullet.ogg", false, mFocusedActor);
		HealthComponent* health = mFocusedActor->GetComponent<HealthComponent>();
		if (health && !health->IsDead())
		{
			health->TakeDamage(DAMAGE, GetWorldPosition());
		}
		mFireRateTimer = 0.0f;
	}
}

void TurretHead::UpdateFallingState(float deltaTime)
{
	mParent->SetPosition(mParent->GetPosition() + mFallVelocity * deltaTime);
	if (CheckForTeleport())
	{
		return;
	}
	mFallVelocity += (Vector3(0.0f, 0.0f, GRAVITY) * deltaTime);
	if (mFallVelocity.Length() > TERMINAL_VELOCITY)
	{
		mFallVelocity.Normalize();
		mFallVelocity *= TERMINAL_VELOCITY;
	}
	std::vector<Actor*> colliders = GetGame()->GetColliders();
	CollisionComponent* parentCollision = mParent->GetComponent<CollisionComponent>();
	for (size_t i = 0; i < colliders.size(); i++)
	{
		if (colliders[i] != mParent)
		{
			Vector3 offset;
			CollSide side = parentCollision->GetMinOverlap(
				colliders[i]->GetComponent<CollisionComponent>(), offset);
			if (side != CollSide::None)
			{
				mParent->SetPosition(mParent->GetPosition() + offset);
				if (side == CollSide::Top && mFallVelocity.z < 0)
				{
					Vector3 newPosition = mParent->GetPosition();
					newPosition.z -= GROUND_OFFSET;
					Die();

					TurretBase* base = dynamic_cast<TurretBase*>(colliders[i]);
					if (base != nullptr)
					{
						newPosition.z -= parentCollision->GetHeight() / 2.0f;
						base->Die();
					}

					mParent->SetPosition(newPosition);
				}
			}
		}
	}
}

void TurretHead::UpdateDeadState(float deltaTime)
{
	if (CheckForTeleport())
	{
		ChangeState(TurretState::Falling);
		return;
	}
}

void TurretHead::UpdateTarget()
{
	Actor* currentActor = mLaserComponent->GetLastHitActor();
	HealthComponent* health = nullptr;
	if (currentActor)
	{
		health = currentActor->GetComponent<HealthComponent>();
	}
	bool validTarget = currentActor != nullptr && health != nullptr && !health->IsDead();
	if (validTarget)
	{
		mFocusedActor = currentActor;
	}
}

Quaternion TurretHead::CalcRandRotationInCone()
{
	Vector3 centerPos = GetPosition() + FORWARD_DIST * Vector3::UnitX;
	float randomAngle = Random::GetFloatRange(-Math::Pi, Math::Pi);
	Vector3 offset(0.0f, SIDE_DIST * Math::Cos(randomAngle), FORWARD_DIST * Math::Sin(randomAngle));
	Vector3 pivot = offset + centerPos;
	Vector3 direction = pivot - GetPosition();
	direction.Normalize();
	float angle = Vector3::Dot(direction, Vector3::UnitX);
	Vector3 axis = Vector3::Cross(direction, Vector3::UnitX);
	return Quaternion(axis, angle);
}

bool TurretHead::CheckForTeleport()
{
	if (mTeleportCooldown > 0 || GetGame()->GetOrangePortal() == nullptr ||
		GetGame()->GetBluePortal() == nullptr)
	{
		return false;
	}

	Portal* hitPortal = nullptr;
	Portal* exitPortal = nullptr;
	CollisionComponent* parentCollision = mParent->GetComponent<CollisionComponent>();
	if (parentCollision->Intersect(GetGame()->GetOrangePortal()->GetCollision()))
	{
		hitPortal = GetGame()->GetOrangePortal();
		exitPortal = GetGame()->GetBluePortal();
	}
	else if (parentCollision->Intersect(GetGame()->GetBluePortal()->GetCollision()))
	{
		hitPortal = GetGame()->GetBluePortal();
		exitPortal = GetGame()->GetOrangePortal();
	}

	if (hitPortal == nullptr)
	{
		return false;
	}

	mTeleportCooldown = TELEPORT_BUFFER_TIME;
	mParent->SetPosition(exitPortal->GetPosition());
	mFallVelocity += exitPortal->GetQuatForward() * TELEPORT_STRENGTH;

	return true;
}

void TurretHead::Die()
{
	ChangeState(TurretState::Dead);
	mParent->SetQuat(Quaternion(Vector3::UnitX, Math::PiOver2));
	mLaserComponent->DisableLaser();
}

void TurretHead::TakeDamage()
{
	AudioSystem* audio = GetGame()->GetAudio();
	if (audio->GetSoundState(mVOHandle) == SoundState::Playing)
	{
		audio->PlaySound("TurretFriendlyFire.ogg");
	}
}