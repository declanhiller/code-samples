#include "EnergyLauncher.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "CollisionComponent.h"
#include "Door.h"
#include "Pellet.h"
#include "AudioSystem.h"

EnergyLauncher::EnergyLauncher(Game* game, float cooldown, std::string doorId)
: Actor(game)
{
	MeshComponent* meshComp = new MeshComponent(this);
	Mesh* mesh = GetGame()->GetRenderer()->GetMesh("Assets/Meshes/EnergyLauncher.gpmesh");
	meshComp->SetMesh(mesh);
	CollisionComponent* collision = new CollisionComponent(this);
	collision->SetSize(SIZE, SIZE, SIZE);

	GetGame()->AddCollider(this);

	mCooldown = cooldown;

	mDoorId = doorId;
}

EnergyLauncher::~EnergyLauncher()
{

	GetGame()->RemoveCollider(this);
}

void EnergyLauncher::OnUpdate(float deltaTime)
{
	if (mDoorId.empty() || !GetGame()->GetDoor(mDoorId)->GetOpen())
	{
		mTimer += deltaTime;
		if (mTimer >= mCooldown)
		{
			Fire();
			mTimer = 0.0f;
		}
	}
}

void EnergyLauncher::Fire()
{
	Pellet* pellet = new Pellet(GetGame());
	pellet->SetPosition(GetPosition() + GetQuatForward() * FORWARD_DIST);
	pellet->SetQuat(Quaternion(Vector3::UnitZ, GetRotation()));
	pellet->CalcWorldTransform();

	GetGame()->GetAudio()->PlaySound("PelletFire.ogg", false, this);
}