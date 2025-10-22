#include "Actor.h"

class PlayerMesh : public Actor
{
public:
	PlayerMesh(Game* game);

protected:
	void OnUpdate(float deltaTime) override;

private:
	const Vector3 SCALE = Vector3(1.0f, 2.5f, 2.5f);
	const Vector3 MESH_POSITION = Vector3(300.0f, -250.0f, 0.4f);

	class CameraComponent* mCamera;
};