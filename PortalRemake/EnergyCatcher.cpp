#include "EnergyCatcher.h"
#include "Renderer.h"
#include "Game.h"
#include "MeshComponent.h"
#include "CollisionComponent.h"
#include "Pellet.h"
#include "Door.h"
#include "AudioSystem.h"

EnergyCatcher::EnergyCatcher(Game* game, std::string doorId)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/EnergyCatcher.gpmesh"));

	CollisionComponent* collision = new CollisionComponent(this);
	collision->SetSize(SIZE, SIZE, SIZE);

	GetGame()->AddCollider(this);

	mDoorId = doorId;
}

EnergyCatcher::~EnergyCatcher()
{
	GetGame()->RemoveCollider(this);
}

void EnergyCatcher::CatchPellet(Pellet* pellet)
{
	pellet->SetPosition(GetPosition() + GetForwardVector() * DIST);
	mActivated = true;
	if (!mDoorId.empty())
	{
		GetGame()->GetDoor(mDoorId)->Open();
	}

	GetGame()->GetAudio()->PlaySound("PelletFire.ogg", false, this);
}