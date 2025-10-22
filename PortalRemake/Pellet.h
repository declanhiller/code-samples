#include "Actor.h"

class Pellet : public Actor
{
public:
	Pellet(Game* game);

protected:
	void OnUpdate(float deltaTime) override;

private:
	const float SIZE = 25.0f;

	const float MOVE_SPEED = 500.0f;

	const float BUFFER = 0.25f;
	float mTimer = 0.0f;

	class CollisionComponent* mCollision;

	void CalcTeleport(class Portal* in, class Portal* exit);

	bool mIsCaught = false;

	void SetGreen();

	bool mIsGreen = false;

	const float DAMAGE = 100.0f;
};