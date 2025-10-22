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
    //hitbox that traces along the given bone as long as it's active
    public class SlashingHitbox : Hitbox
    {
        public class SlashingHitboxInfo : SpecificHitboxTypeData
        {
            //start and end local positions of boxes along bone transform
            public Vector3 LocalStartOffset;
            public Vector3 LocalEndOffset;

            //number of boxes to create between start and end offsets
            public int NumberOfBoxes;

            //additional padding between different frame box overlaps on the local x-axis
            public float BoxPadding;
            //how far a singular box goes down the Z-axis
            public float BoxDepth;

            //vertical offsets from entity owners
            public float MinYOffset;
            public float MaxYOffset;

            public override HitboxType Type => HitboxType.Slash;
        }

        private SlashingHitboxInfo _info;

        private Vector3[] _lastWorldPositions;

        protected float HalfYBoxSize;
        protected float LocalYMidpoint;

        protected float HalfBoxDepth;
        protected float HalfBoxPadding;

        public SlashingHitbox(Transform boneOwner, EntityInfo entityOwner, HashSet<EntityInfo> container,
            LayerMask mask, SlashingHitboxInfo info, params IHitEffectInfo[] applyOnHit) : base(boneOwner, entityOwner,
            container, mask, applyOnHit)
        {
            _info = info;

            _lastWorldPositions = GetWorldPositions();

            //vertical axis box size will always be the same so we can precompute
            HalfYBoxSize = (_info.MaxYOffset - _info.MinYOffset) / 2.0f;

            LocalYMidpoint = (_info.MinYOffset + _info.MaxYOffset) / 2.0f;

            HalfBoxDepth = _info.BoxDepth;
            HalfBoxPadding = _info.BoxPadding;
        }

        public override void Tick(float deltaTime)
        {
            Vector3[] currentPositions = GetWorldPositions();

            bool hitWasBlocked = false;
            Dictionary<Collider, List<Vector3>> allHitsThisFrame = new();
            
            //rotation of current bone to determine rotation of box on this frame
            float yRot = GetBoneOwner().rotation.eulerAngles.y;
            Quaternion boxRotation = Quaternion.AngleAxis(yRot, Vector3.up);
            
            for (int i = 0; i < _info.NumberOfBoxes; ++i)
            {
                //calculate box that surrounds both the last frame position and the current frame position of the offsets off the bone
                Vector3 lastPosition = _lastWorldPositions[i];
                Vector3 currentPosition = currentPositions[i];

                Vector3 boxCenter = (lastPosition + currentPosition) / 2;
                Vector3 halfBoxBounds = new Vector3((currentPosition - lastPosition).magnitude / 2.0f + HalfBoxPadding,
                    HalfYBoxSize, HalfBoxDepth);

                Collider[] hits = Physics.OverlapBox(boxCenter, halfBoxBounds, boxRotation, GetCollisionMask());
                ExtDebug.DrawBox(boxCenter, halfBoxBounds, boxRotation, Color.red);

                //handle hit colliders by either adding them to things that we already hit or creating a new collider hit in the map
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

            Vector3 entityPosition = GetEntityOwner().transform.position;

            //notify entities about the hits
            foreach ((Collider hitCollider, List<Vector3> hitPositions) in allHitsThisFrame)
            {
                //average out positions to get a more accurate "hit impact position"
                Vector3 averagedHitLocation = AverageOutPositions(hitPositions);

                if (NotifyHit(hitCollider,
                        new HitInfo(null, new InstigatorPositionInfo(entityPosition),
                            new HitImpactPositionInfo(averagedHitLocation)),
                        out EntityHitResult result))
                {
                    if (result.Blocked)
                    {
                        hitWasBlocked = true;
                    }
                }
            }

            //if hit was blocked by something prematurely then stop the hitbox instead of letting it run it's duration
            if (hitWasBlocked)
            {
                End();
            }

            _lastWorldPositions = currentPositions;
        }

        protected Vector3 AverageOutPositions(List<Vector3> positions)
        {
            Vector3 total = Vector3.zero;
            foreach (Vector3 pos in positions)
            {
                total += pos;
            }

            return total / positions.Count;
        }

        private Vector3[] GetWorldPositions()
        {
            Vector3[] positions = new Vector3[_info.NumberOfBoxes];

            Transform entityTransform = GetEntityOwner().transform;
            Transform boneTransform = GetBoneOwner();
            
            //use bone matrix to transform offsets into world space
            Matrix4x4 mat = Matrix4x4.TRS(boneTransform.position, boneTransform.rotation, Vector3.one);

            for (int i = 0; i < _info.NumberOfBoxes; ++i)
            {
                Vector3 offset;
                
                if (_info.NumberOfBoxes == 1)
                {
                    offset = (_info.LocalStartOffset + _info.LocalEndOffset) / 2.0f;
                }
                else
                {
                    offset = Vector3.Lerp(_info.LocalStartOffset, _info.LocalEndOffset,
                        (float)i / (_info.NumberOfBoxes - 1));
                }
                
                positions[i] = mat * new Vector4(offset.x, offset.y, offset.z, 1.0f);
                
                //due to top down nature of game we want hitboxes to be on the same vertical plane always
                positions[i].y = entityTransform.position.y + LocalYMidpoint;
            }

            return positions;
        }
    }
}