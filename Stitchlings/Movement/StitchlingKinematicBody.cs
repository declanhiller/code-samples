using System;
using System.Collections.Generic;
using System.Numerics;
using UnityEngine;
using UnityEngine.Serialization;
using Vector3 = UnityEngine.Vector3;

namespace Stitch.Player.Movement
{
    public class StitchlingKinematicBody : MonoBehaviour
    {
        [FormerlySerializedAs("physicsSettings")] [SerializeField] private StitchlingPhysicsSettings _physicsSettings;

        [FormerlySerializedAs("collideLayers")] [SerializeField] private LayerMask _collideLayers;
        
        //State Data
        private bool _isGrounded;
        public bool IsGrounded() => _isGrounded;

        private bool _onLedge;
        public bool GetOnLedge() => _onLedge;

        public event Action OnLanded;
        public event Action OnEnteredAir;
        
        public Vector3 directionToLedge { get; private set; }
        
        private FloorInfo _floorInfo;
        
        private Vector3 _lastTickPosition;

        private Vector3 _worldInput;
        
        private void Start()
        {
            CalculateGrounded();
        }

        public void Move(Vector3 moveDelta, StitchlingPhysicsMoveSettings moveSettings)
        {
            if (moveSettings.ReorientateMovementToGround && _isGrounded)
            {
                Vector3 groundNormal = _floorInfo.normal;
                AdjustMoveDeltaToNormal(ref moveDelta, groundNormal);
            }

            switch (moveSettings.RunSlideResponseOnMove)
            {
                case StitchlingPhysicsSweepResponse.StepDontSlide:
                    RecomputeMoveDeltaThroughStepAndSlide(ref moveDelta, false);
                    break;
                case StitchlingPhysicsSweepResponse.StepAndSlide:
                    RecomputeMoveDeltaThroughStepAndSlide(ref moveDelta, true);
                    break;
                case StitchlingPhysicsSweepResponse.Stop:
                    RecomputeMoveDeltaThroughStop(ref moveDelta);
                    break;
            }

            if (moveSettings.ReorientateMovementToGround && _isGrounded)
            {
                AdjustMoveDeltaToSnapToGround(ref moveDelta);
            }
            
            transform.position += moveDelta;
            CalculateGrounded();
        }

        private void RecomputeMoveDeltaThroughStop(ref Vector3 moveDelta)
        {
            bool didHit = SweepPlayer(transform.position, moveDelta, out RaycastHit hitInfo);
            if (!didHit) return;
            moveDelta = moveDelta.normalized * hitInfo.distance;
        }

        private void CalculateGrounded()
        {
            bool didHit = SweepForFloor(transform.position, 0.5f, out RaycastHit hitInfo);

            if (!didHit)
            {
                _isGrounded = false;
                return;
            }

            bool prevGrounded = _isGrounded;
            
            _floorInfo.normal = hitInfo.normal;
            _floorInfo.DistanceFromPlayer = hitInfo.distance;
            _isGrounded = _floorInfo.DistanceFromPlayer <= _physicsSettings.SkinWidth;

            if (!prevGrounded && _isGrounded)
            {
                OnLanded?.Invoke();
            } else if (prevGrounded && !_isGrounded)
            {
                OnEnteredAir?.Invoke();
            }

            if (_isGrounded)
            {
                Vector3 xzHitPos = hitInfo.point;
                xzHitPos.y = 0.0f;
                Vector3 xzCurrentFeetPos = transform.position + GetLocalFeetLocation();
                xzCurrentFeetPos.y = 0.0f;
                Vector3 xzDistanceFromCenter = xzHitPos - xzCurrentFeetPos;

                if (xzDistanceFromCenter.sqrMagnitude > 0.05f * 0.05f)
                {
                    bool lineHitGround = SweepLineForFloor(transform.position + GetLocalFeetLocation(), _physicsSettings.MaxStepHeight,
                        out RaycastHit lineInfo);
                
                    if (lineHitGround)
                    {
                        _onLedge = false;
                        return;
                    }

                    _onLedge = true;
                    directionToLedge = xzDistanceFromCenter.normalized;
                }
                else
                {
                    _onLedge = false;
                }
            }
        }

        private void AdjustMoveDeltaToSnapToGround(ref Vector3 moveDelta)
        {
            bool didHit = SweepForFloor(transform.position + moveDelta, _physicsSettings.MaxStepHeight, out RaycastHit hitInfo);
            if (!didHit) return;
            moveDelta += hitInfo.distance * Vector3.down;
        }

        private void AdjustMoveDeltaToNormal(ref Vector3 moveDelta, Vector3 normal)
        {
            if (Vector3.Dot(Vector3.up, normal) >= 0.99f)
            {
                return;
            }
            
            moveDelta = Vector3.ProjectOnPlane(moveDelta, normal).normalized * moveDelta.magnitude;
        }

        private void RecomputeMoveDeltaThroughStepAndSlide(ref Vector3 moveDelta, bool slide)
        {
            Vector3 tempMoveDelta = moveDelta;
            Vector3 position = transform.position;
            Vector3 adjustedDelta = Vector3.zero;
            int iterationCounter = 0;
            while (++iterationCounter < _physicsSettings.MaxSweepIterations)
            {
                bool didHit = SweepPlayer(position, tempMoveDelta, out RaycastHit hitInfo);
                
                if (didHit)
                {
                    //calculate how much of the move was unobstructed and apply
                    Vector3 successfulMoveDelta = tempMoveDelta.normalized * (hitInfo.distance);

                    if (successfulMoveDelta.magnitude <= _physicsSettings.SkinWidth)
                    {
                        successfulMoveDelta = Vector3.zero;
                    }

                    adjustedDelta += successfulMoveDelta;

                    position += successfulMoveDelta;

                    float hitAngle = Vector3.Angle(Vector3.up, hitInfo.normal);

                    Vector3 worldFeetPosition = position + GetLocalFeetLocation();
                    float groundAngle = Vector3.Angle(Vector3.up, _floorInfo.normal) * Mathf.Deg2Rad;
                    float additionalHeight = Mathf.Tan(groundAngle) * _physicsSettings.PlayerRadius;
                    float stepHeight = hitInfo.point.y - (worldFeetPosition.y + successfulMoveDelta.y + additionalHeight);
                    Debug.DrawLine(hitInfo.point, worldFeetPosition, Color.green);
                    if (hitAngle > _physicsSettings.MaxWalkableSlopeAngle && stepHeight > 0 && stepHeight <= _physicsSettings.MaxStepHeight) //check if step, if so need to snap up
                    {
                        Vector3 oldPosition = position;
                        position.y = hitInfo.point.y + _physicsSettings.PlayerHeight * 0.5f;

                        Vector3 stepDelta = position - oldPosition;
                        
                        adjustedDelta += stepDelta;
                        
                        //move rest
                        tempMoveDelta -= successfulMoveDelta;
                    }
                    else if(slide) //just a wall so slide
                    {
                        Vector3 remainderMoveDelta = tempMoveDelta - successfulMoveDelta;
                        float remainderDistance = remainderMoveDelta.magnitude;

                        //hit wall or floor, changes how we use remaining move delta to slide
                        if (hitAngle <= _physicsSettings.MaxWalkableSlopeAngle) //hit floor, slide with full magnitude
                        {
                            tempMoveDelta = Vector3.ProjectOnPlane(remainderMoveDelta, hitInfo.normal).normalized * remainderDistance;
                        }
                        else //hit wall, slide with scaled magnitude
                        {
                            //remove y component so no vector is projected upwards
                            remainderMoveDelta.y = 0;
                            remainderMoveDelta.Normalize();
                            remainderMoveDelta *= remainderDistance;

                            Vector3 xzNormal = hitInfo.normal;
                            xzNormal.y = 0;
                            xzNormal.Normalize();

                            tempMoveDelta = Vector3.ProjectOnPlane(remainderMoveDelta, xzNormal);
                        }
                    }
                }
                else
                {
                    //entire move was successful so just apply to regular
                    adjustedDelta += tempMoveDelta;
                    break;
                }
            }
            moveDelta = adjustedDelta;
        }

        private bool SweepPlayer(Vector3 position, Vector3 moveDeltaToSweep, out RaycastHit hitInfo)
        {
            float moveDistance = moveDeltaToSweep.magnitude + _physicsSettings.SkinWidth;
            Vector3 capsulePntOffset = GetUpCapsuleOffset();
            bool didHit = Physics.CapsuleCast(position + capsulePntOffset, position - capsulePntOffset,
                _physicsSettings.PlayerRadius - (_physicsSettings.SkinWidth), moveDeltaToSweep.normalized, out hitInfo,
                moveDistance, _collideLayers, QueryTriggerInteraction.Ignore);
            
            if (didHit)
            {
                hitInfo.distance -= _physicsSettings.SkinWidth;
            }
            
            return didHit;
        }

        private bool SweepForFloor(Vector3 position, float distanceToSweep, out RaycastHit hitInfo)
        {
            //uncomment when I feel like implementing better falling off cliff behavior
            //keep velocity when stitchling reaches past midpoint and put into fall state from there
            
            // Vector3 worldFeetLocation = rb.position + GetLocalFeetLocation();
            // bool didHit = Physics.Raycast(worldFeetLocation, Vector3.down, out hitInfo, physicsSettings.MaxWalkableLedgeHeight, collideLayers, QueryTriggerInteraction.Ignore);
            //
            // if (didHit)
            // {
            //     hitInfo.distance -= physicsSettings.SkinWidth;
            // }
            //
            // return didHit;

            bool didHit = SweepPlayer(position, Vector3.down * distanceToSweep, out hitInfo);
            return didHit;
        }

        private bool SweepLineForFloor(Vector3 position, float distanceToSweep, out RaycastHit hitInfo)
        {
            Vector3 worldFeetLocation = position + GetLocalFeetLocation();
            bool didHit = Physics.Raycast(worldFeetLocation, Vector3.down, out hitInfo, distanceToSweep, _collideLayers, QueryTriggerInteraction.Ignore);
            
            if (didHit)
            {
                hitInfo.distance -= _physicsSettings.SkinWidth;
            }
            
            return didHit;
        }
        
        private Vector3 GetUpCapsuleOffset()
        {
            return (_physicsSettings.PlayerHeight / 2.0f - _physicsSettings.PlayerRadius) * Vector3.up;
        }
        
        private Vector3 GetLocalFeetLocation()
        {
            return (_physicsSettings.PlayerHeight / 2.0f) * Vector3.down;
        }
        
    }

    [Serializable]
    public struct StitchlingPhysicsSettings
    {
        [FormerlySerializedAs("playerHeight")] [SerializeField] private float _playerHeight;
        public float PlayerHeight => _playerHeight;
        
        [FormerlySerializedAs("playerRadius")] [SerializeField] private float _playerRadius;
        public float PlayerRadius => _playerRadius;

        [FormerlySerializedAs("skinWidth")] [SerializeField] private float _skinWidth;
        public float SkinWidth => _skinWidth;
        
        [FormerlySerializedAs("maxSweepIterations")] [SerializeField] private float _maxSweepIterations;
        public float MaxSweepIterations => _maxSweepIterations;
        
        [FormerlySerializedAs("maxWalkableSlopeAngle")] [SerializeField] private float _maxWalkableSlopeAngle;
        public float MaxWalkableSlopeAngle => _maxWalkableSlopeAngle;

        [FormerlySerializedAs("maxWalkableLedgeHeight")] [SerializeField] private float maxStepHeight;
        public float MaxStepHeight => maxStepHeight;
    }

    [Serializable]
    public struct FloorInfo
    {
        public Vector3 normal;
        [FormerlySerializedAs("distanceFromGround")] public float DistanceFromPlayer;
    }

    public enum StitchlingPhysicsSweepResponse
    {
        Ignore, StepAndSlide, StepDontSlide, Stop
    }
    
    public struct StitchlingPhysicsMoveSettings
    {
        [FormerlySerializedAs("runSlideResponseOnMove")] public StitchlingPhysicsSweepResponse RunSlideResponseOnMove;
        [FormerlySerializedAs("reorientateMovementToGround")] public bool ReorientateMovementToGround;

        public static StitchlingPhysicsMoveSettings GroundSettings = new()
        {
            RunSlideResponseOnMove = StitchlingPhysicsSweepResponse.StepAndSlide,
            ReorientateMovementToGround = true,
        };

        public static StitchlingPhysicsMoveSettings DashSettings = new()
        {
            RunSlideResponseOnMove = StitchlingPhysicsSweepResponse.StepDontSlide,
            ReorientateMovementToGround = true,
        };

        public static StitchlingPhysicsMoveSettings FallingSettings = new()
        {
            RunSlideResponseOnMove = StitchlingPhysicsSweepResponse.Stop,
            ReorientateMovementToGround = false,
        };

        public static StitchlingPhysicsMoveSettings BurrowSettings = new()
        {
            RunSlideResponseOnMove = StitchlingPhysicsSweepResponse.StepAndSlide,
            ReorientateMovementToGround = true,
        };
    }
}