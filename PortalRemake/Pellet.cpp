#include "Pellet.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "CollisionComponent.h"
#include "Portal.h"
#include "EnergyCatcher.h"
#include "EnergyCube.h"
#include "EnergyGlass.h"
#include "HealthComponent.h"
#include "Player.h"

Pellet::Pellet(Game* game)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/Sphere.gpmesh"));
	meshComp->SetTextureIndex(1);

	mCollision = new CollisionComponent(this);
	mCollision->SetSize(SIZE, SIZE, SIZE);
}

void Pellet::OnUpdate(float deltaTime)
{

	if (mIsCaught)
	{
		return;
	}

	Vector3 newPosition = GetPosition() + GetQuatForward() * MOVE_SPEED * deltaTime;
	SetPosition(newPosition);
	mTimer += deltaTime;

	if (mCollision->Intersect(GetGame()->GetPlayer()->GetComponent<CollisionComponent>()))
	{
		GetGame()->GetAudio()->PlaySound("PelletDeath.ogg", false, this, false);
		GetGame()->GetPlayer()->GetComponent<HealthComponent>()->TakeDamage(DAMAGE, GetPosition());
		SetState(ActorState::Destroy);
		return;
	}

	if (mTimer > BUFFER)
	{

		Portal* bluePortal = GetGame()->GetBluePortal();
		Portal* orangePortal = GetGame()->GetOrangePortal();
		if (bluePortal && orangePortal)
		{
			Portal* collidedWithPortal = nullptr;
			Portal* exitPortal = nullptr;
			if (mCollision->Intersect(bluePortal->GetCollision()))
			{
				collidedWithPortal = bluePortal;
				exitPortal = orangePortal;
			}
			else if (mCollision->Intersect(orangePortal->GetCollision()))
			{
				collidedWithPortal = orangePortal;
				exitPortal = bluePortal;
			}

			if (collidedWithPortal != nullptr)
			{
				CalcTeleport(collidedWithPortal, exitPortal);
				return;
			}
		}

		const std::vector<Actor*>& colliders = GetGame()->GetColliders();
		for (size_t i = 0; i < colliders.size(); i++)
		{
			if (mCollision->Intersect(colliders[i]->GetComponent<CollisionComponent>()))
			{
				EnergyCatcher* catcher = dynamic_cast<EnergyCatcher*>(colliders[i]);
				EnergyCube* cube = dynamic_cast<EnergyCube*>(colliders[i]);
				EnergyGlass* glass = dynamic_cast<EnergyGlass*>(colliders[i]);
				if (catcher && !catcher->IsActivated())
				{
					mIsCaught = true;
					catcher->CatchPellet(this);
					break;
				}
				else if (cube)
				{
					SetGreen();
					break;
				}
				else if (glass && mIsGreen)
				{
					break;
				}

				HealthComponent* health = colliders[i]->GetComponent<HealthComponent>();
				bool shouldDestroy = true;
				if (health != nullptr)
				{
					if (health->IsDead())
					{
						shouldDestroy = false;
					}
					health->TakeDamage(DAMAGE, GetPosition());
				}
				if (shouldDestroy)
				{
					GetGame()->GetAudio()->PlaySound("PelletDeath.ogg", false, this, false);
					SetState(ActorState::Destroy);
				}
			}
		}
	}
}

void Pellet::SetGreen()
{
	mIsGreen = true;
	GetComponent<MeshComponent>()->SetTextureIndex(2);
}

void Pellet::CalcTeleport(Portal* in, Portal* exit)
{

	mTimer = 0.0f;

	Vector3 newForwardFacing = in->GetPortalOutVector(GetQuatForward(), exit, 0.0f);
	Vector3 newPosition = in->GetPortalOutVector(GetPosition(), exit, 1.0f);

	Quaternion quat;
	float dot = Vector3::Dot(Vector3::UnitX, newForwardFacing);
	if (dot >= 0.95f)
	{
		quat = Quaternion::Identity;
	}
	else if (dot <= -0.95f)
	{
		quat = Quaternion(Vector3::UnitZ, Math::Pi);
	}
	else
	{
		Vector3 axis = Vector3::Cross(Vector3::UnitX, newForwardFacing);
		quat = Quaternion(axis, Math::Acos(dot));
	}

	SetQuat(quat);

	SetPosition(newPosition);
}