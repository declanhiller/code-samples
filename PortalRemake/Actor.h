#pragma once
#include <vector>
#include <SDL2/SDL_stdinc.h>
#include "Math.h"

enum class ActorState
{
	Active,
	Paused,
	Destroy
};

class Actor
{
public:
	Actor(class Game* game, Actor* parent = nullptr);
	virtual ~Actor();

	// Update function called from Game (not overridable)
	void Update(float deltaTime);
	// ProcessInput function called from Game (not overridable)
	void ProcessInput(const Uint8* keyState, Uint32 mouseButtons, const Vector2& relativeMouse);

	// Getters/setters
	const Vector3& GetPosition() const { return mPosition; }
	void SetPosition(const Vector3& pos) { mPosition = pos; }
	const Vector3& GetScale() const { return mScale; }
	void SetScale(float scale) { mScale = Vector3(scale, scale, scale); }
	void SetScale(const Vector3 scale) { mScale = scale; }
	const Quaternion& GetQuat() const { return mQuat; }
	void SetQuat(const Quaternion& quaternion) { mQuat = quaternion; }
	const Vector3 GetQuatForward() const
	{
		Vector3 fwd = Vector3::Transform(Vector3::UnitX, mQuat);
		fwd.Normalize();
		return fwd;
	}

	float GetRotation() const { return mRotation; }
	void SetRotation(float rotation) { mRotation = rotation; }
	float GetRoll() const { return mRollAngle; }
	void SetRoll(float roll) { mRollAngle = roll; }
	const Vector3 GetForwardVector() const
	{
		Vector3 forwardVector = Vector3(Math::Cos(mRotation), Math::Sin(mRotation), 0.0f);
		forwardVector.Normalize();
		return forwardVector;
	}
	const Vector3 GetRightVector() const
	{
		Vector3 forwardVector = Vector3(Math::Cos(mRotation + Math::PiOver2),
										Math::Sin(mRotation + Math::PiOver2), 0.0f);
		forwardVector.Normalize();
		return forwardVector;
	}

	const Matrix4& GetWorldTransform() const { return mWorldTransform; }

	Matrix4 GetWorldRotTrans() const;

	const Vector3 GetWorldPosition() const { return mWorldTransform.GetTranslation(); }
	const Vector3 GetWorldForward() const { return mWorldTransform.GetXAxis(); }

	Actor* GetParent() const { return mParent; }
	void AddChild(Actor* child);
	void RemoveChild(Actor* child);

	void CalcWorldTransform();

	ActorState GetState() const { return mState; }
	void SetState(ActorState state) { mState = state; }

	class Game* GetGame() { return mGame; }

	// Returns component of type T, or null if doesn't exist
	template <typename T>
	T* GetComponent() const
	{
		for (auto c : mComponents)
		{
			T* t = dynamic_cast<T*>(c);
			if (t != nullptr)
			{
				return t;
			}
		}

		return nullptr;
	}

protected:
	// Any actor-specific update code (overridable)
	virtual void OnUpdate(float deltaTime);
	// Any actor-specific update code (overridable)
	virtual void OnProcessInput(const Uint8* keyState, Uint32 mouseButtons,
								const Vector2& relativeMouse);

	class Game* mGame;
	// Actor's state
	ActorState mState;

	// Transform
	Vector3 mPosition;
	Vector3 mScale;
	float mRotation;
	float mRollAngle;
	Quaternion mQuat;

	Matrix4 mWorldTransform;

	// Components
	std::vector<class Component*> mComponents;

	Actor* mParent = nullptr;
	std::vector<Actor*> mChildren;
	bool mInheritScale = false;

private:
	friend class Component;
	// Adds component to Actor (this is automatically called
	// in the component constructor)
	void AddComponent(class Component* c);
};
