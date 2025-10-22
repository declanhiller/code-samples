#include "Actor.h"
#include <string>

class Prop : public Actor
{
public:
	Prop(Game* game, std::string meshName, bool useCollision, bool useAlpha);
	~Prop();

private:
	bool mUsingCollision;
};