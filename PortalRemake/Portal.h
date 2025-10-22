#pragma once
#include "Actor.h"

class Portal : public Actor
{
public:
	Portal(class Game* game, bool isBlue);

	Vector3 GetPortalOutVector(const Vector3& initial, Portal* exitPortal, float w);

	float GetPortalLookAtDistance() const { return PORTAL_LOOK_AT_DISTANCE; }

	void SetCollision(Vector3 surfaceNormal);

	class CollisionComponent* GetCollision() const { return mCollision; }

protected:
	void OnUpdate(float deltaTime) override;

private:
	void CalcViewMatrix(struct PortalData& portalData, Portal* exitPortal);

	const float PORTAL_LOOK_AT_DISTANCE = 50.0f;

	bool mIsBlue;

	const Vector3 X_SIZE = Vector3(110.0f, 125.0f, 10.0f);
	const Vector3 Y_SIZE = Vector3(10.0f, 125.0f, 110.0f);
	const Vector3 Z_SIZE = Vector3(110.0f, 10.0f, 125.0f);

	class CollisionComponent* mCollision = nullptr;
};
