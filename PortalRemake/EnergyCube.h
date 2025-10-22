#include "Actor.h"

class EnergyCube : public Actor
{
public:
	EnergyCube(Game* game);
	~EnergyCube();

private:
	const float SIZE = 25.0f;
};