#include "Actor.h"

class EnergyGlass : public Actor
{
public:
	EnergyGlass(Game* game);
	~EnergyGlass();

private:
	const float SIZE = 1.0f;
};