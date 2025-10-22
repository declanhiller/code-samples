#pragma once
#include "Actor.h"

class Block : public Actor
{
public:
	Block(Game* game);
	~Block();

private:
	const float SCALE = 64.0f;
	const Vector3 COLLISION_SIZE = Vector3(1.0f, 1.0f, 1.0f);
};