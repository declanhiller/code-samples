#include "TurretBase.h"
#include "MeshComponent.h"
#include "CollisionComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "TurretHead.h"
#include "HealthComponent.h"

TurretBase::TurretBase(Game* game)
: Actor(game)
{
	SetScale(SCALE);

	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/TurretBase.gpmesh"));

	CollisionComponent* collision = new CollisionComponent(this);
	collision->SetSize(COLLISION_SIZE.x, COLLISION_SIZE.y, COLLISION_SIZE.z);

	game->AddCollider(this);

	mHead = new TurretHead(game, this);

	HealthComponent* health = new HealthComponent(this);
	health->SetOnDeath([this] {
		Die();
	});

	health->SetOnDamage([this](const Vector3& location) {
		mHead->TakeDamage();
	});
}

TurretBase::~TurretBase()
{
	GetGame()->RemoveCollider(this);
}

void TurretBase::Die()
{
	mHead->Die();
}