#pragma once
#include "Component.h"
#include "Math.h"

class CameraComponent : public Component
{
public:
	CameraComponent(Actor* owner);

	void Update(float deltaTime) override;

	float GetPitchSpeed() const { return mPitchSpeed; }
	void SetPitchSpeed(float speed) { mPitchSpeed = speed; }

	float GetPitchAngle() const { return mPitchAngle; }

	void ResetCamera();

	Vector3 GetForwardVector() const { return mCameraForward; }

private:
	const float TARGET_DISTANCE = 50.0f;

	const float PITCH_CLAMP_ANGLE = Math::Pi / 2.1f;

	float mPitchAngle = 0.0f;
	float mPitchSpeed = 0.0f;

	Vector3 mCameraForward;
};