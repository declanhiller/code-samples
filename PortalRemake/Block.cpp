#include "Block.h"
#include "CollisionComponent.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"

Block::Block(Game* game)
: Actor(game)
{
	SetScale(SCALE);

	CollisionComponent* collider = new CollisionComponent(this);
	collider->SetSize(COLLISION_SIZE.x, COLLISION_SIZE.y, COLLISION_SIZE.z);
	game->AddCollider(this);

	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/Cube.gpmesh"));
}

Block::~Block()
{
}