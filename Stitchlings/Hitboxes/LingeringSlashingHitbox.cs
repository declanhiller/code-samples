using System;
using System.Collections.Generic;
using _Stitchlings.Scripts.HitboxDetectionSystem.NewHitboxes;
using Stitch.Animation;
using Stitch.EntityMetadata;
using Stitch.HitboxDetectionSystem.DamageReceivers;
using Unity.Cinemachine;
using UnityEngine;

namespace Stitch.HitboxDetectionSystem.NewHitboxes
{
    //hitbox that traces a lingering arc hitbox that lingers with the player for it's lifetime
    public class LingeringSlashingHitbox : SlashingHitbox
    {
        public class LingeringSlashingHitboxInfo : SlashingHitbox.SlashingHitboxInfo
        {
            //start angle of arc in degrees
            public float StartAngle;
            //end angle of arc in degrees
            public float EndAngle;

            //number of steps to trace along the arc
            public int NumberOfSteps;

            public override HitboxType Type => HitboxType.LingeringSlash;
        }

        private LingeringSlashingHitboxInfo _info;

        private List<Vector3[]> _steps = new();

        public LingeringSlashingHitbox(Transform boneOwner, EntityInfo entityOwner, HashSet<EntityInfo> container,
            LayerMask mask, LingeringSlashingHitboxInfo info, params IHitEffectInfo[] applyOnHit) : base(
            boneOwner, entityOwner, container, mask, info, applyOnHit)
        {
            _info = info;
            //pre calculates all the positions along the arc when the hitbox is created and then we can use a matrix to make sure it moves along with the owner
            CreateCastPositions();
        }

        private void CreateCastPositions()
        {
            for (int stepIdx = 0; stepIdx < _info.NumberOfSteps; ++stepIdx)
            {
                //create quaternion to rotate from offset to local owner space
                float angle = Mathf.Lerp(_info.StartAngle, _info.EndAngle, (float)stepIdx / (_info.NumberOfSteps - 1));
                Quaternion quaternionStep = Quaternion.AngleAxis(angle, Vector3.up);

                Vector3[] localPositions = new Vector3[_info.NumberOfBoxes];

                for (int boxIdx = 0; boxIdx < _info.NumberOfBoxes; ++boxIdx)
                {
                    Vector3 offset;

                    if (_info.NumberOfBoxes == 1)
                    {
                        offset = (_info.LocalStartOffset + _info.LocalEndOffset) / 2.0f;
                    }
                    else
                    {
                        offset = Vector3.Lerp(_info.LocalStartOffset, _info.LocalEndOffset,
                            (float)boxIdx / (_info.NumberOfBoxes - 1));
                    }

                    localPositions[boxIdx] = quaternionStep * offset;
                    
                }

                _steps.Add(localPositions);
            }
        }

        public override void Tick(float deltaTime)
        {
            Dictionary<Collider, List<Vector3>> allHitsThisFrame = new();
            Matrix4x4 mat = GetEntityOwner().transform.localToWorldMatrix;

            //loop through all steps and cast between given positions
            for (int i = 1; i < _steps.Count; ++i)
            {
                Vector3[] previousCastData = _steps[i - 1];
                Vector3[] currentCastData = _steps[i];

                CastBetweenSteps(previousCastData, currentCastData, mat, allHitsThisFrame);
            }

            bool hitWasBlocked = false;

            foreach ((Collider hitCollider, List<Vector3> hitPositions) in allHitsThisFrame)
            {
                Vector3 averagedHitLocation = AverageOutPositions(hitPositions);

                if (NotifyHit(hitCollider,
                        new HitInfo(null, new InstigatorPositionInfo(GetEntityOwner().transform.position),
                            new HitImpactPositionInfo(averagedHitLocation)),
                        out EntityHitResult result))
                {
                    if (result.Blocked)
                    {
                        hitWasBlocked = true;
                    }
                }
            }

            //handle premature block
            if (hitWasBlocked)
            {
                End();
            }
        }

        private void CastBetweenSteps(Vector3[] previousCastData, Vector3[] currentCastData,
            Matrix4x4 mat,
            Dictionary<Collider, List<Vector3>> allHitsThisFrame)
        {
            for (int i = 0; i < previousCastData.Length; ++i)
            {
                //transform local positions into world positions for casting
                Vector3 lastPosition = previousCastData[i];
                lastPosition = mat * new Vector4(lastPosition.x, lastPosition.y, lastPosition.z, 1.0f);
                Vector3 currentPosition = currentCastData[i];
                currentPosition = mat * new Vector4(currentPosition.x, currentPosition.y, currentPosition.z, 1.0f);
                //flatten out boxes on vertical axis so they all exist at same level
                float flatY = GetEntityOwner().transform.position.y + LocalYMidpoint;
                lastPosition.y = flatY;
                currentPosition.y = flatY;

                //get box rotation based on which way the steps are going
                float yRot = GetYRotation(lastPosition, currentPosition);
                Quaternion boxRotation = Quaternion.AngleAxis(yRot, Vector3.up);

                Vector3 boxCenter = (lastPosition + currentPosition) / 2;
                Vector3 halfBoxBounds = new Vector3(HalfBoxDepth,
                    HalfYBoxSize, (currentPosition - lastPosition).magnitude / 2.0f + HalfBoxPadding);

                Collider[] hits = Physics.OverlapBox(boxCenter, halfBoxBounds, boxRotation, GetCollisionMask());
                ExtDebug.DrawBox(boxCenter, halfBoxBounds, boxRotation, Color.red);

                //add hits into map
                foreach (Collider col in hits)
                {
                    if (allHitsThisFrame.ContainsKey(col))
                    {
                        allHitsThisFrame[col].Add(currentPosition);
                    }
                    else
                    {
                        allHitsThisFrame.Add(col, new List<Vector3> { currentPosition });
                    }
                }
            }
        }
        
        protected float GetYRotation(Vector3 lastPosition, Vector3 currentPosition)
        {
            Vector3 direction = currentPosition - lastPosition;
            direction.y = 0;
            direction.Normalize();
            if (direction.AlmostZero())
            {
                return 0.0f;
            }

            return Vector3.SignedAngle(Vector3.forward, direction, Vector3.up);
        }
    }
}