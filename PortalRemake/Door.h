#include "Actor.h"
#include <string>

class Door : public Actor
{
public:
	Door(Game* game, std::string name);

	~Door();

	void Open();

	bool GetOpen() const { return mIsOpen; }

protected:
	void OnUpdate(float deltaTime) override;

private:
	std::string mName;

	bool mIsOpen = false;

	Actor* mLeftDoor;
	Actor* mRightDoor;

	const float OPEN_TIME = 1.0f;
	float mTimer = 0.0f;
	const Vector3 LEFT_END = Vector3(0.0f, -100.0f, 0.0f);
	const Vector3 RIGHT_END = Vector3(0.0f, 100.0f, 0.0f);
};