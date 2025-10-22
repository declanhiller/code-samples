#include "EnergyGlass.h"
#include "MeshComponent.h"
#include "CollisionComponent.h"
#include "Game.h"
#include "Renderer.h"

EnergyGlass::EnergyGlass(Game* game)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this, true);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/Cube.gpmesh"));
	meshComp->SetTextureIndex(17);

	CollisionComponent* collision = new CollisionComponent(this);
	collision->SetSize(SIZE, SIZE, SIZE);

	game->AddCollider(this);
}

EnergyGlass::~EnergyGlass()
{
	mGame->RemoveCollider(this);
}