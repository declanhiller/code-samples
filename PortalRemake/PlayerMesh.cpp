#include "PlayerMesh.h"
#include "MeshComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "CameraComponent.h"
#include "Player.h"

PlayerMesh::PlayerMesh(Game* game)
: Actor(game)
{
	MeshComponent* meshComponent = new MeshComponent(this);
	meshComponent->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/PortalGun.gpmesh"));

	SetScale(SCALE);

	mCamera = GetGame()->GetPlayer()->GetComponent<CameraComponent>();
}

void PlayerMesh::OnUpdate(float deltaTime)
{
	Vector3 worldPos = GetGame()->GetRenderer()->Unproject(MESH_POSITION);
	SetPosition(worldPos);
	Quaternion pitchQuat(Vector3::UnitY, mCamera->GetPitchAngle());
	Quaternion yawQuat(Vector3::UnitZ, mCamera->GetOwner()->GetRotation());
	SetQuat(Quaternion::Concatenate(pitchQuat, yawQuat));
}