#pragma once
#include "MeshComponent.h"
#include "SegmentCast.h"
#include <vector>

class LaserComponent : public MeshComponent
{
public:
	LaserComponent(Actor* owner);

	void Update(float deltaTime) override;

	void Draw(class Shader* shader) override;

	void SetIgnoreActor(class Actor* actor) { mIgnoreActor = actor; }

	class Actor* GetLastHitActor() const { return mLastHitActor; }

	void DisableLaser() { mEnabled = false; }

private:
	std::vector<LineSegment> mSegments;

	const float LENGTH = 350.0f;

	const float EXIT_PORTAL_LENGTH = 5.5f;

	Matrix4 ConvertSegmentToMatrix(LineSegment segment) const;

	LineSegment CalculateLineSegmentTeleport(LineSegment inSegment, CastInfo hitInfo,
											 class Portal* inPortal,
											 class Portal* exitPortal) const;

	class Actor* mIgnoreActor = nullptr;

	class Actor* mLastHitActor = nullptr;

	bool mEnabled = true;
};