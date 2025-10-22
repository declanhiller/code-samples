#include "Actor.h"
#include <string>

class EnergyLauncher : public Actor
{
public:
	EnergyLauncher(Game* game, float cooldown, std::string doorId);
	~EnergyLauncher();

protected:
	void OnUpdate(float deltaTime) override;

private:
	void Fire();

	const float SIZE = 50.0f;

	float mCooldown = 5.0f;
	float mTimer = 0.0f;

	const float FORWARD_DIST = 20.0f;

	std::string mDoorId;
};