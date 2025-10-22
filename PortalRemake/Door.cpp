#include "Door.h"
#include "CollisionComponent.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "AudioSystem.h"

Door::Door(Game* game, std::string name)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this);
	Mesh* mesh = GetGame()->GetRenderer()->GetMesh("Assets/Meshes/DoorFrame.gpmesh");
	meshComp->SetMesh(mesh);

	CollisionComponent* collision = new CollisionComponent(this);
	collision->SetSize(mesh->GetWidth(), mesh->GetHeight(), mesh->GetDepth());
	GetGame()->AddCollider(this);

	mName = name;

	mLeftDoor = new Actor(game, this);
	MeshComponent* leftMeshComp = new MeshComponent(mLeftDoor);
	leftMeshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/DoorLeft.gpmesh"));

	mRightDoor = new Actor(game, this);
	MeshComponent* rightMeshComp = new MeshComponent(mRightDoor);
	rightMeshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/DoorRight.gpmesh"));
}

Door::~Door()
{
	GetGame()->RemoveCollider(this);
}

void Door::Open()
{
	mIsOpen = true;
	GetGame()->RemoveCollider(this);
	GetGame()->GetAudio()->PlaySound("DoorOpen.ogg", false, this);
}

void Door::OnUpdate(float deltaTime)
{
	if (mIsOpen)
	{
		mTimer += deltaTime;
		Vector3 leftPos = Vector3::Lerp(Vector3::Zero, LEFT_END, mTimer / OPEN_TIME);
		Vector3 rightPos = Vector3::Lerp(Vector3::Zero, RIGHT_END, mTimer / OPEN_TIME);
		mLeftDoor->SetPosition(leftPos);
		mRightDoor->SetPosition(rightPos);
	}
}