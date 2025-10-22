#include "LaserComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "Actor.h"
#include "Shader.h"
#include "MeshComponent.h"
#include "Mesh.h"
#include "Texture.h"
#include "VertexArray.h"
#include "Portal.h"

LaserComponent::LaserComponent(Actor* owner)
: MeshComponent(owner)
{
	SetMesh(GetGame()->GetRenderer()->GetMesh("Assets/Meshes/Laser.gpmesh"));
}

void LaserComponent::Update(float deltaTime)
{

	if (!mEnabled)
	{
		return;
	}

	mSegments.clear();

	LineSegment firstSeg(mOwner->GetWorldPosition(),
						 mOwner->GetWorldPosition() + mOwner->GetWorldForward() * LENGTH);

	CastInfo info;
	bool didHit = SegmentCast(GetGame()->GetActors(), firstSeg, info, mIgnoreActor);
	if (didHit)
	{
		mLastHitActor = info.mActor;
		firstSeg = LineSegment(mOwner->GetWorldPosition(), info.mPoint);
		if (GetGame()->GetOrangePortal() != nullptr && GetGame()->GetBluePortal() != nullptr)
		{
			Portal* hitPortal = nullptr;
			Portal* exitPortal = nullptr;
			if (info.mActor == GetGame()->GetOrangePortal())
			{
				hitPortal = GetGame()->GetOrangePortal();
				exitPortal = GetGame()->GetBluePortal();
			}
			else if (info.mActor == GetGame()->GetBluePortal())
			{
				hitPortal = GetGame()->GetBluePortal();
				exitPortal = GetGame()->GetOrangePortal();
			}

			if (hitPortal != nullptr)
			{
				LineSegment exitSegment = CalculateLineSegmentTeleport(firstSeg, info, hitPortal,
																	   exitPortal);
				CastInfo outOfPortalInfo;
				bool hitOutOfPortal = SegmentCast(GetGame()->GetActors(), exitSegment,
												  outOfPortalInfo, exitPortal);
				if (hitOutOfPortal)
				{
					exitSegment.mEnd = outOfPortalInfo.mPoint;
				}

				mLastHitActor = outOfPortalInfo.mActor;

				mSegments.push_back(exitSegment);
			}
		}
	}
	else
	{
		mLastHitActor = nullptr;
	}

	mSegments.push_back(firstSeg);

	if (mLastHitActor == GetGame()->GetOrangePortal() ||
		mLastHitActor == GetGame()->GetBluePortal())
	{
		mLastHitActor = nullptr;
	}
}

void LaserComponent::Draw(Shader* shader)
{

	if (!mEnabled)
		return;

	for (size_t i = 0; i < mSegments.size(); i++)
	{
		if (mMesh)
		{
			// Set the world transform
			shader->SetMatrixUniform("uWorldTransform", ConvertSegmentToMatrix(mSegments[i]));
			// Set the active texture
			Texture* t = mMesh->GetTexture(mTextureIndex);
			if (t)
			{
				t->SetActive();
			}
			// Set the mesh's vertex array as active
			VertexArray* va = mMesh->GetVertexArray();
			va->SetActive();
			// Draw
			glDrawElements(GL_TRIANGLES, va->GetNumIndices(), GL_UNSIGNED_INT, nullptr);
		}
	}
}

Matrix4 LaserComponent::ConvertSegmentToMatrix(LineSegment segment) const
{
	Matrix4 scale = Matrix4::CreateScale(segment.Length(), 1.0f, 1.0f);

	Vector3 segmentDir = segment.mEnd - segment.mStart;
	segmentDir.Normalize();
	float dot = Vector3::Dot(Vector3::UnitX, segmentDir);
	Quaternion quat;
	if (dot == 1.0f)
	{
		quat = Quaternion::Identity;
	}
	else if (dot == -1.0f)
	{
		quat = Quaternion(Vector3::UnitZ, Math::Pi);
	}
	else
	{
		Vector3 axis = Vector3::Cross(Vector3::UnitX, segmentDir);
		axis.Normalize();
		float angle = Math::Acos(dot);
		quat = Quaternion(axis, angle);
	}
	Matrix4 rotation = Matrix4::CreateFromQuaternion(quat);
	Matrix4 translation = Matrix4::CreateTranslation(segment.PointOnSegment(0.5f));
	return scale * rotation * translation;
}

LineSegment LaserComponent::CalculateLineSegmentTeleport(LineSegment inSegment, CastInfo hitInfo,
														 Portal* inPortal, Portal* exitPortal) const
{
	Vector3 segmentDir = inSegment.mEnd - inSegment.mStart;
	segmentDir.Normalize();

	Vector3 exitSegmentDirection = inPortal->GetPortalOutVector(segmentDir, exitPortal, 0.0f);
	Vector3 exitSegmentStart = inPortal->GetPortalOutVector(hitInfo.mPoint, exitPortal, 1.0f) +
							   exitSegmentDirection * EXIT_PORTAL_LENGTH;

	LineSegment exitSegment(exitSegmentStart, exitSegmentStart + exitSegmentDirection * LENGTH);

	return exitSegment;
}
