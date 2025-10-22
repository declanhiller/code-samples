#include "CameraComponent.h"
#include "Game.h"
#include "Actor.h"
#include "Renderer.h"

CameraComponent::CameraComponent(Actor* owner)
: Component(owner)
{
}

void CameraComponent::Update(float deltaTime)
{
	mPitchAngle += mPitchSpeed * deltaTime;
	mPitchAngle = Math::Clamp(mPitchAngle, -PITCH_CLAMP_ANGLE, PITCH_CLAMP_ANGLE);

	Matrix4 pitchMatrix = Matrix4::CreateRotationY(mPitchAngle);
	Matrix4 yawMatrix = Matrix4::CreateRotationZ(GetOwner()->GetRotation());
	Matrix4 combMat = pitchMatrix * yawMatrix;

	Vector3 transformedForward = Vector3::Transform(Vector3::UnitX, combMat);
	mCameraForward = transformedForward;

	Vector3 targetLookPos = GetOwner()->GetPosition() + mCameraForward * TARGET_DISTANCE;

	Matrix4 viewMatrix = Matrix4::CreateLookAt(GetOwner()->GetPosition(), targetLookPos,
											   Vector3::UnitZ);

	GetGame()->GetRenderer()->SetViewMatrix(viewMatrix);
}

void CameraComponent::ResetCamera()
{
	mPitchAngle = 0;
	mPitchSpeed = 0;
}