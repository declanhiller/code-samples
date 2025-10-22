#include "Actor.h"

class PortalGun : public Actor
{
public:
	PortalGun(Game* game);

	class CollisionComponent* GetCollision() const { return mCollision; }

protected:
	void OnUpdate(float deltaTime) override;

private:
	const Vector3 COLLISION_SIZE = Vector3(8.0f);

	const float ROTATION_RATE = Math::Pi;

	class CollisionComponent* mCollision;
};