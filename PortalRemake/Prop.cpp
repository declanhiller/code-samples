#include "Prop.h"
#include "MeshComponent.h"
#include "CollisionComponent.h"
#include "Game.h"
#include "Renderer.h"

Prop::Prop(Game* game, std::string meshName, bool useCollision, bool useAlpha)
: Actor(game)
{
	MeshComponent* meshComponent = new MeshComponent(this, useAlpha);
	Mesh* mesh = game->GetRenderer()->GetMesh(meshName);
	meshComponent->SetMesh(mesh);

	if (useCollision)
	{
		CollisionComponent* collider = new CollisionComponent(this);
		collider->SetSize(mesh->GetWidth(), mesh->GetHeight(), mesh->GetHeight());
		game->AddCollider(this);
		mUsingCollision = true;
	}
}

Prop::~Prop()
{
	if (mUsingCollision)
	{
		mGame->RemoveCollider(this);
	}
}