#include "Actor.h"
#include "Game.h"
#include "Component.h"
#include <algorithm>

Actor::Actor(Game* game, Actor* parent)
: mGame(game)
, mState(ActorState::Active)
, mPosition(Vector3::Zero)
, mScale(1.0f)
, mRotation(0.0f)
, mRollAngle(0.0f)
, mParent(parent)
{
	//adds itself to the game
	if (mParent == nullptr)
	{
		mGame->AddActor(this);
	}
	else
	{
		mParent->AddChild(this);
	}
}

Actor::~Actor()
{

	while (!mChildren.empty())
	{
		delete mChildren.back();
	}

	//removes itself from the game
	if (mParent == nullptr)
	{
		mGame->RemoveActor(this);
	}
	else
	{
		mParent->RemoveChild(this);
	}
	for (int i = 0; i < mComponents.size(); i++)
	{
		//delete all component pointers
		delete mComponents[i];
	}
	GetGame()->GetAudio()->RemoveActor(this);
}

void Actor::Update(float deltaTime)
{
	CalcWorldTransform();
	//update components if active
	if (mState == ActorState::Active)
	{
		for (int i = 0; i < mComponents.size(); i++)
		{
			//actually update component
			mComponents[i]->Update(deltaTime);
		}
	}
	//call actual update impl
	OnUpdate(deltaTime);
	CalcWorldTransform();
	for (int i = 0; i < mChildren.size(); i++)
	{
		mChildren[i]->Update(deltaTime);
	}
}

void Actor::OnUpdate(float deltaTime)
{
}

void Actor::ProcessInput(const Uint8* keyState, Uint32 mouseButtons, const Vector2& relativeMouse)
{
	//process input if active
	if (mState == ActorState::Active)
	{
		for (int i = 0; i < mComponents.size(); i++)
		{
			//send input to the components
			mComponents[i]->ProcessInput(keyState, mouseButtons, relativeMouse);
		}
	}
	//process input in the actor
	OnProcessInput(keyState, mouseButtons, relativeMouse);
}

void Actor::OnProcessInput(const Uint8* keyState, Uint32 mouseButtons, const Vector2& relativeMouse)
{
}

void Actor::AddComponent(Component* c)
{
	mComponents.emplace_back(c);
	std::sort(mComponents.begin(), mComponents.end(), [](Component* a, Component* b) {
		return a->GetUpdateOrder() < b->GetUpdateOrder();
	});
}

void Actor::CalcWorldTransform()
{

	Matrix4 scaleMatrix = Matrix4::CreateScale(mScale.x, mScale.y, mScale.z);
	Matrix4 translationMatrix = Matrix4::CreateTranslation(mPosition);
	Matrix4 rotZMatrix = Matrix4::CreateRotationZ(mRotation);
	Matrix4 rotXMatrix = Matrix4::CreateRotationX(mRollAngle);
	Matrix4 quatMatrix = Matrix4::CreateFromQuaternion(mQuat);

	Matrix4 baseMat = scaleMatrix * rotZMatrix * rotXMatrix * quatMatrix * translationMatrix;

	if (mParent != nullptr)
	{
		baseMat *= mInheritScale ? mParent->GetWorldTransform() : mParent->GetWorldRotTrans();
	}

	mWorldTransform = baseMat;
}

Matrix4 Actor::GetWorldRotTrans() const
{
	Matrix4 translationMatrix = Matrix4::CreateTranslation(mPosition);
	Matrix4 rotZMatrix = Matrix4::CreateRotationZ(mRotation);
	Matrix4 rotXMatrix = Matrix4::CreateRotationX(mRollAngle);
	Matrix4 quatMatrix = Matrix4::CreateFromQuaternion(mQuat);

	Matrix4 baseMat = rotZMatrix * rotXMatrix * quatMatrix * translationMatrix;

	if (mParent != nullptr)
	{
		baseMat *= mParent->GetWorldRotTrans();
	}

	return baseMat;
}

void Actor::AddChild(Actor* child)
{
	mChildren.push_back(child);
}

void Actor::RemoveChild(Actor* child)
{
	auto iter = std::find(mChildren.begin(), mChildren.end(), child);
	if (iter != mChildren.end())
	{
		mChildren.erase(iter);
	}
}
