#pragma once
#include "Actor.h"

class TurretBase : public Actor
{
public:
	TurretBase(Game* game);
	~TurretBase();

	void Die();

private:
	const float SCALE = 0.75f;
	const Vector3 COLLISION_SIZE = Vector3(25.0f, 110.0f, 25.0f);

	class TurretHead* mHead;
};