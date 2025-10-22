#include "PortalGun.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "CollisionComponent.h"

PortalGun::PortalGun(Game* game)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/PortalGun.gpmesh"));

	mCollision = new CollisionComponent(this);
	mCollision->SetSize(COLLISION_SIZE.x, COLLISION_SIZE.y, COLLISION_SIZE.z);
}

void PortalGun::OnUpdate(float deltaTime)
{
	SetRotation(GetRotation() + ROTATION_RATE * deltaTime);
}