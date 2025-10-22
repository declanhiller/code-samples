#include "CollisionComponent.h"
#include "Actor.h"
#include <algorithm>

CollisionComponent::CollisionComponent(class Actor* owner)
: Component(owner)
, mWidth(0.0f)
, mHeight(0.0f)
, mDepth(0.0f)
{
}

CollisionComponent::~CollisionComponent()
{
}

bool CollisionComponent::Intersect(const CollisionComponent* other) const
{
	Vector3 thisMin = GetMin();
	Vector3 thisMax = GetMax();
	Vector3 otherMin = other->GetMin();
	Vector3 otherMax = other->GetMax();

	bool noIntersection = thisMax.x < otherMin.x || thisMax.y < otherMin.y ||
						  thisMax.z < otherMin.z || otherMax.x < thisMin.x ||
						  otherMax.y < thisMin.y || otherMax.z < thisMin.z;

	return !noIntersection;
}

Vector3 CollisionComponent::GetMin() const
{
	Vector3 v = mOwner->GetPosition();
	v.x -= mDepth * mOwner->GetScale().x / 2.0f;
	v.y -= mWidth * mOwner->GetScale().y / 2.0f;
	v.z -= mHeight * mOwner->GetScale().z / 2.0f;
	return v;
}

Vector3 CollisionComponent::GetMax() const
{
	Vector3 v = mOwner->GetPosition();
	v.x += mDepth * mOwner->GetScale().x / 2.0f;
	v.y += mWidth * mOwner->GetScale().y / 2.0f;
	v.z += mHeight * mOwner->GetScale().z / 2.0f;
	return v;
}

Vector3 CollisionComponent::GetCenter() const
{
	return mOwner->GetPosition();
}

CollSide CollisionComponent::GetMinOverlap(const CollisionComponent* other, Vector3& offset) const
{
	offset = Vector3::Zero;

	if (!Intersect(other))
	{
		return CollSide::None;
	}

	Vector3 thisMin = GetMin();
	Vector3 thisMax = GetMax();

	Vector3 otherMin = other->GetMin();
	Vector3 otherMax = other->GetMax();

	float frontOverlap = otherMax.x - thisMin.x;
	float backOverlap = otherMin.x - thisMax.x;

	float topOverlap = otherMax.z - thisMin.z;
	float bottomOverlap = otherMin.z - thisMax.z;

	float rightOverlap = otherMax.y - thisMin.y;
	float leftOverlap = otherMin.y - thisMax.y;

	CollSide current = CollSide::Front;
	float shortestOverlap = Math::Abs(frontOverlap);
	float tempShortestOverlap = 0;

	tempShortestOverlap = Math::Min(shortestOverlap, Math::Abs(backOverlap));
	current = tempShortestOverlap == shortestOverlap ? current : CollSide::Back;
	shortestOverlap = tempShortestOverlap;

	tempShortestOverlap = Math::Min(shortestOverlap, Math::Abs(topOverlap));
	current = tempShortestOverlap == shortestOverlap ? current : CollSide::Top;
	shortestOverlap = tempShortestOverlap;

	tempShortestOverlap = Math::Min(shortestOverlap, Math::Abs(bottomOverlap));
	current = tempShortestOverlap == shortestOverlap ? current : CollSide::Bottom;
	shortestOverlap = tempShortestOverlap;

	tempShortestOverlap = Math::Min(shortestOverlap, Math::Abs(rightOverlap));
	current = tempShortestOverlap == shortestOverlap ? current : CollSide::Right;
	shortestOverlap = tempShortestOverlap;

	tempShortestOverlap = Math::Min(shortestOverlap, Math::Abs(leftOverlap));
	current = tempShortestOverlap == shortestOverlap ? current : CollSide::Left;

	switch (current)
	{
	case CollSide::Front:
		offset.x = frontOverlap;
		break;
	case CollSide::Back:
		offset.x = backOverlap;
		break;
	case CollSide::Top:
		offset.z = topOverlap;
		break;
	case CollSide::Bottom:
		offset.z = bottomOverlap;
		break;
	case CollSide::Right:
		offset.y = rightOverlap;
		break;
	case CollSide::Left:
		offset.y = leftOverlap;
		break;
	case CollSide::None:
		break;
	}

	return current;
}
