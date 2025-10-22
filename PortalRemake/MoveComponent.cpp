#include "MoveComponent.h"
#include "Actor.h"

MoveComponent::MoveComponent(class Actor* owner)
: Component(owner, 50)
, mAngularSpeed(0.0f)
, mForwardSpeed(0.0f)
, mStrafeSpeed(0.0f)
{
}

void MoveComponent::Update(float deltaTime)
{
	//computer the rotation needed for tis frame
	float nextRotation = mOwner->GetRotation() + mAngularSpeed * deltaTime;
	//apply rotation
	mOwner->SetRotation(nextRotation);
	//computer the position to move the ship too
	Vector3 nextPosition = mOwner->GetPosition() +
						   mOwner->GetForwardVector() * mForwardSpeed * deltaTime;
	nextPosition += mOwner->GetRightVector() * mStrafeSpeed * deltaTime;
	//apply position
	mOwner->SetPosition(nextPosition);
}
