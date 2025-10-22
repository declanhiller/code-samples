#include "Actor.h"
#include <string>

class EnergyCatcher : public Actor
{
public:
	EnergyCatcher(Game* game, std::string doorId);
	~EnergyCatcher();

	void CatchPellet(class Pellet* pellet);

	bool IsActivated() const { return mActivated; }

private:
	const float SIZE = 50.0f;
	const float DIST = 40.0f;

	bool mActivated = false;

	std::string mDoorId;
};