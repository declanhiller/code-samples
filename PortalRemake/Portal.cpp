#include "Portal.h"
#include "Game.h"
#include "PortalMeshComponent.h"
#include "Renderer.h"
#include "Player.h"
#include "CameraComponent.h"
#include "CollisionComponent.h"

Portal::Portal(class Game* game, bool isBlue)
: Actor(game)
{
	PortalMeshComponent* portalMesh = new PortalMeshComponent(this);
	portalMesh->SetTextureIndex(isBlue ? 0 : 1);

	MeshComponent* meshComp = new MeshComponent(this, true);
	meshComp->SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/Portal.gpmesh"));
	meshComp->SetTextureIndex(isBlue ? 2 : 3);

	mIsBlue = isBlue;
}

Vector3 Portal::GetPortalOutVector(const Vector3& initial, Portal* exitPortal, float w)
{
	Matrix4 modelMatrix = GetWorldTransform();
	modelMatrix.Invert();
	Vector3 localVec = Vector3::Transform(initial, modelMatrix, w);
	Matrix4 zMatrix = Matrix4::CreateRotationZ(Math::Pi);
	// zMatrix *= exitPortal->GetWorldTransform();
	Vector3 worldVecForExit = Vector3::Transform(localVec, zMatrix, w);
	worldVecForExit = Vector3::Transform(worldVecForExit, exitPortal->GetWorldTransform(), w);
	return worldVecForExit;
}

void Portal::CalcViewMatrix(struct PortalData& portalData, Portal* exitPortal)
{
	if (exitPortal == nullptr)
	{
		portalData.mView = Matrix4::CreateScale(0.0f);
		return;
	}

	Vector3 eye = GetPortalOutVector(GetGame()->GetPlayer()->GetPosition(), exitPortal, 1.0f);

	Vector3 forward = GetPortalOutVector(GetGame()->GetPlayer()->GetCamera()->GetForwardVector(),
										 exitPortal, 0.0f);

	Vector3 up = exitPortal->GetWorldTransform().GetZAxis();

	Matrix4 viewMatrix = Matrix4::CreateLookAt(eye, eye + forward * PORTAL_LOOK_AT_DISTANCE, up);

	portalData.mView = viewMatrix;
	portalData.mCameraPos = eye;
	portalData.mCameraForward = forward;
	portalData.mCameraUp = up;
}

void Portal::OnUpdate(float deltaTime)
{
	Portal* exitPortal = mIsBlue ? GetGame()->GetOrangePortal() : GetGame()->GetBluePortal();
	CalcViewMatrix(mIsBlue ? GetGame()->GetRenderer()->GetBluePortal()
						   : GetGame()->GetRenderer()->GetOrangePortal(),
				   exitPortal);
}

void Portal::SetCollision(Vector3 surfaceNormal)
{
	mCollision = new CollisionComponent(this);
	if (Math::Abs(surfaceNormal.x) > 0.1f)
	{
		mCollision->SetSize(X_SIZE.x, X_SIZE.y, X_SIZE.z);
	}
	else if (Math::Abs(surfaceNormal.y) > 0.1f)
	{
		mCollision->SetSize(Y_SIZE.x, Y_SIZE.y, Y_SIZE.z);
	}
	else
	{
		mCollision->SetSize(Z_SIZE.x, Z_SIZE.y, Z_SIZE.z);
	}
}
