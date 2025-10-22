#include "EnergyCube.h"
#include "MeshComponent.h"
#include "CollisionComponent.h"
#include "Game.h"
#include "Renderer.h"

EnergyCube::EnergyCube(Game* game)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/EnergyCube.gpmesh"));

	CollisionComponent* collision = new CollisionComponent(this);
	collision->SetSize(SIZE, SIZE, SIZE);
	game->AddCollider(this);
}

EnergyCube::~EnergyCube()
{
	mGame->RemoveCollider(this);
}