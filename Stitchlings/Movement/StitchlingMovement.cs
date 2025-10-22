using System;
using Stitch.Stats;
using Stitch.Stats.BaseStatTypes;
using Stitch.Player.CameraSystem;
using Stitch.Player.Input;
using Stitch.Player.Character.StateMachine.Movement.States;
using UnityEngine;
using UnityEngine.InputSystem;
using UnityEngine.Serialization;
using Vector2 = UnityEngine.Vector2;
using Vector3 = UnityEngine.Vector3;

//TODO: THINGS I WANT TO IMPROVE/FIX
//1. NEED TO CHECK WHICH IS MORE PROPER FOR OUR USE CASE, rigidbody.position or transform.position
//2. Jittering on obtuse angle corners when doing wall slide response
//3. Character does not ledges at all...it just snaps, need to work with designers to see how gravity should feel

namespace Stitch.Player.Movement
{
    public class StitchlingMovement : MonoBehaviour, IStitchlingInputRegisterable, IMovement
    {
        [FormerlySerializedAs("physics")] [SerializeField]
        private StitchlingKinematicBody kinematicBody;

        [FormerlySerializedAs("statsOwner")] [SerializeField]
        private StatsContainer _statsOwner;

        private FloatStat _speedStat = new(StatType.Speed);
        public FloatStat GetSpeedStat() => _speedStat;

        [FormerlySerializedAs("mesh")] [SerializeField]
        private Transform _mesh;

        //roll data
        [FormerlySerializedAs("rollCurve")] [SerializeField]
        private AnimationCurve _rollCurve;

        [FormerlySerializedAs("staminaToConsumeForRoll")] [SerializeField]
        private float _staminaToConsumeForRoll;

        private Vector3 _currentRollVelocity;

        [FormerlySerializedAs("startTimeOfRollInvincibility")] [SerializeField]
        private float _startTimeOfRollInvincibility;

        [FormerlySerializedAs("endTimeOfRollInvincibility")] [SerializeField]
        private float _endTimeOfRollInvincibility;

        public event Action OnRollInvincibilityStarted;
        public event Action OnRollInvincibilityEnded;
        private bool _isInInvincibleRoll;

        [SerializeField] private AnimationCurve _knockbackStrengthCurve;
        private Vector3 _knockBackDirection;
        private float _knockBackStrength;

        [SerializeField] private AnimationCurve _punchMoveSpeedCurve;

        //fall values
        [FormerlySerializedAs("gravityConstant")] [SerializeField]
        private float _gravityConstant = 20.0f;

        [FormerlySerializedAs("maxFallSpeed")] [SerializeField]
        private float _maxFallSpeed = 20.0f;

        [FormerlySerializedAs("startFallingSpeed")] [SerializeField]
        private float _startFallingSpeed = 0.0f;

        private float _yVelocity;
        private float _startFallHeight;

        [FormerlySerializedAs("fallRecoveryTime")] [SerializeField]
        private AnimationCurve _fallRecoveryTime;

        private float _recoveryCooldown;

        private float _curveTimer;

        private GroundState _groundedState;
        public GroundState GetGroundedState() => _groundedState;

        private InputAction _moveAction;

        private Vector2 _localInput = Vector2.zero;

        private bool _rollInBuffer;

        private bool _isEnabled = true;

        [FormerlySerializedAs("blockSpeedMultiplier")] [SerializeField]
        private float _blockSpeedMultiplier = 0.2f;

        [FormerlySerializedAs("animator")] [SerializeField]
        private Animator _animator;

        [SerializeField] private bool _locomotionAnimLocked;
        float _actionAnimUnlockTime = -1f;


        private void Awake()
        {
            _statsOwner.UpdateStatRef(ref _speedStat);

            _groundedState = GroundState.Walk;
        }

        private void Start()
        {
            kinematicBody.OnLanded += HandleLanding;
        }

        private void HandleLanding()
        {
            _yVelocity = 0.0f;
            _mesh.localRotation = Quaternion.identity;
            float fallDistance = _startFallHeight - transform.position.y;
            _recoveryCooldown = _fallRecoveryTime.Evaluate(fallDistance);
            _groundedState = _recoveryCooldown <= 0 ? GroundState.Walk : GroundState.Recovery;
            if (_groundedState == GroundState.Recovery)
            {
                _animator.Play("Base Layer.fall_impact");
            }
        }

        private void Update()
        {
            if (_locomotionAnimLocked && Time.time >= _actionAnimUnlockTime)
            {
                EndActionAnimLock();
            }

            if (_moveAction == null) return;
            SetMoveInput(_moveAction.ReadValue<Vector2>());
        }

        private void FixedUpdate()
        {
            if (!_isEnabled)
            {
                return;
            }

            Vector3 worldInput = new Vector3(_localInput.x, 0.0f, _localInput.y);
            if (worldInput.sqrMagnitude > 1.0f)
            {
                worldInput.Normalize();
            }

            bool grounded = kinematicBody.IsGrounded();

            if (kinematicBody.IsGrounded())
            {
                if (_rollInBuffer)
                {
                    _curveTimer = 0.0f;
                    _groundedState = GroundState.Roll;
                    _rollInBuffer = false;
                    _animator.Play("Base Layer.dodge");
                }

                switch (_groundedState)
                {
                    case GroundState.Walk:
                        if (worldInput.sqrMagnitude > 0.0f)
                        {
                            float fullSpeed = _speedStat.GetMaxValue();
                            

                            if (!_locomotionAnimLocked)
                            {
                                _animator.Play("Base Layer.walk");
                            }

                            //TODO: implement this better when design has a better idea of what they want
                            StitchlingMovement[] characters = FindObjectsByType<StitchlingMovement>(FindObjectsSortMode.None);
                            foreach (StitchlingMovement m in characters)
                            {
                                if (m != this)
                                {
                                    Vector3 vector = transform.position - m.transform.position;
                                    Vector3 nextVector = vector + worldInput * (fullSpeed * Time.deltaTime);
                                    if (nextVector.magnitude > vector.magnitude && nextVector.magnitude >
                                        CameraManager.Instance.GetMaxDistanceBetweenPlayers())
                                    {
                                        transform.forward = worldInput.normalized;
                                        return;
                                    }
                                }
                            }

                            kinematicBody.Move(worldInput * (fullSpeed * Time.deltaTime),
                                StitchlingPhysicsMoveSettings.GroundSettings);
                            transform.forward = worldInput.normalized;
                        }

                        break;
                    case GroundState.Roll:
                        float speed = _rollCurve.Evaluate(_curveTimer);
                        kinematicBody.Move(transform.forward * speed * Time.deltaTime,
                            StitchlingPhysicsMoveSettings.DashSettings);
                        _currentRollVelocity = transform.forward * speed;
                        _curveTimer += Time.deltaTime;
                        if (!_isInInvincibleRoll && _curveTimer >= _startTimeOfRollInvincibility)
                        {
                            _isInInvincibleRoll = true;
                            OnRollInvincibilityStarted?.Invoke();
                        }
                        else if (_isInInvincibleRoll && _curveTimer >= _endTimeOfRollInvincibility)
                        {
                            _isInInvincibleRoll = false;
                            OnRollInvincibilityEnded?.Invoke();
                        }

                        if (_curveTimer > _rollCurve[_rollCurve.length - 1].time)
                        {
                            if (_isInInvincibleRoll)
                            {
                                _isInInvincibleRoll = false;
                                OnRollInvincibilityEnded?.Invoke();
                            }

                            if (!_locomotionAnimLocked)
                            {
                                _animator.Play("Base Layer.walk");
                            }

                            _groundedState = GroundState.Walk;
                        }

                        break;
                    case GroundState.Recovery:
                        _recoveryCooldown -= Time.deltaTime;
                        if (_recoveryCooldown <= 0)
                        {
                            if (!_locomotionAnimLocked)
                            {
                                _animator.Play("Base Layer.Idle");
                            }

                            _animator.Play("Base Layer.Idle");
                            _groundedState = GroundState.Walk;
                        }

                        break;
                    case GroundState.Knockback:
                        float knockbackSpeed = _knockbackStrengthCurve.Evaluate(_curveTimer) * _knockBackStrength;
                        kinematicBody.Move(_knockBackDirection * knockbackSpeed * Time.deltaTime,
                            StitchlingPhysicsMoveSettings.DashSettings);
                        _curveTimer += Time.deltaTime;
                        if (_curveTimer > _knockbackStrengthCurve[_knockbackStrengthCurve.length - 1].time)
                        {
                            if (!_locomotionAnimLocked)
                            {
                                _animator.Play("Base Layer.walk");
                            }

                            _animator.Play("Base Layer.walk");
                            _groundedState = GroundState.Walk;
                        }

                        break;
                    case GroundState.Punch:
                        float punchSpeed = _punchMoveSpeedCurve.Evaluate(_curveTimer);
                        kinematicBody.Move(transform.forward * punchSpeed * Time.deltaTime,
                            StitchlingPhysicsMoveSettings.DashSettings);
                        _curveTimer += Time.deltaTime;
                        if (_curveTimer > _punchMoveSpeedCurve[_punchMoveSpeedCurve.length - 1].time)
                        {
                            if (!_locomotionAnimLocked)
                            {
                                _animator.Play("Base Layer.walk");
                            }

                            _groundedState = GroundState.Walk;
                        }

                        break;
                }
            }

            if (!kinematicBody.IsGrounded())
            {
                //started falling this tick
                if (grounded != kinematicBody.IsGrounded())
                {
                    _yVelocity = -_startFallingSpeed;
                    _startFallHeight = transform.position.y;
                }

                _yVelocity -= Time.deltaTime * _gravityConstant;
                Vector3 fallDelta = Vector3.up * Time.deltaTime * _yVelocity;
                if (_groundedState == GroundState.Roll)
                {
                    fallDelta += _currentRollVelocity * Time.deltaTime;
                }

                kinematicBody.Move(fallDelta, StitchlingPhysicsMoveSettings.FallingSettings);
            }
        }

        public void SetMoveInput(Vector2 localInput)
        {
            Vector3 oldLocalInput = this._localInput;
            this._localInput = localInput;
            if (localInput.magnitude <= 0.05f)
            {
                localInput = Vector2.zero;
            }

            if (this._localInput.magnitude > 1.0f)
            {
                localInput.Normalize();
            }

            if (oldLocalInput.magnitude > 0.0f && this._localInput.magnitude <= 0.0f)
            {
                if (!_locomotionAnimLocked)
                {
                    _animator.Play("Base Layer.Idle");
                }
            }
            else if (oldLocalInput.magnitude <= 0.0f && this._localInput.magnitude > 0.0f)
            {
                if (!_locomotionAnimLocked)
                {
                    _animator.Play("Base Layer.walk");
                }
            }
        }

        public void SetupInput(StitchlingsInput input)
        {
            _moveAction = input.StitchlingPlayer.Move;
            input.StitchlingPlayer.Roll.performed += Roll;
        }

        private void Roll(InputAction.CallbackContext obj)
        {
            if (kinematicBody.IsGrounded())
            {
                _rollInBuffer = true;
            }
        }

        public void KnockBack(Vector3 direction, float strength)
        {
            _groundedState = GroundState.Knockback;
            _knockBackDirection = direction;
            _knockBackStrength = strength;
            _animator.Play("Base Layer.fall");
            _curveTimer = 0.0f;
        }

        public void Punch()
        {
            _groundedState = GroundState.Punch;
            _curveTimer = 0.0f;
        }

        public enum GroundState
        {
            Walk,
            Roll,
            Recovery,
            Knockback,
            Punch
        }

        public void EnableMovement(bool enable)
        {
            _isEnabled = enable;
        }

        //Hugo (temp?) stuff
        public Animator GetAnimator()
        {
            return _animator;
        }

        public void BeginActionAnimLock(float seconds)
        {
            _locomotionAnimLocked = true;
            _actionAnimUnlockTime = Time.time + seconds;
        }

        public void EndActionAnimLock()
        {
            _locomotionAnimLocked = false;
            _actionAnimUnlockTime = -1f;
        }
    }
}