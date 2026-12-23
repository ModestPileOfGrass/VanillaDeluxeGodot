#pragma once

#include "types.h"
#include "ov011/common.h"
#include "main/line_rider.h"
#include "ov010/path_progress_tracker.h"
#include "main/text_reader_and_canvas.h"
#include "ov011/slot_player_state.h"

struct PowerRow;
struct ShootLaunch;
struct StartAnimationRow;

struct ProcessKindRecord;

extern ProcessKindRecord gSlotPlayerRecord;

class ReactiveObject;

class PlaneVector;

class Rotation;

class Vector;

class Process;

extern const PowerRow gPowerTable[7];

extern const u32 gSoundIdByPower[8];

Vector ComputeHalfHeightOffset(s32 power);

extern const s32 gSurfaceRippleAmplitudeIndices[8];

extern const u32 gRandomEmitterIdRows[3][5];

extern const u32 gCenterTransientOffsetXTable[16];

extern const u32 gCenterTransientOffsetYTable[16];

class SlotPlayer;

extern const s32 gVerticalAccelerationTables[2][17];

extern const s32 gVerticalTargetTables[2][5];

class SpinJumpStartParams;

class JumpStartParams;

struct KnockBackStartParams {
    KnockBackStartParams(s32 a, s32 b) : mStartSpeed(a, b) {}

    /* 00 */ PlaneVector mStartSpeed;
    /* 0c */ s16 mVariant;
};

void StartSpinJumpWithParams(SlotPlayer *player, SpinJumpStartParams *params);

void StartJumpWithParams(SlotPlayer *player, JumpStartParams *params);

s32 StartKnockBackLightGrounded(SlotPlayer *object, s32 argument);

BOOL TryEnterSpinJumpWithParams(SlotPlayer *object, SpinJumpStartParams *record);

void StartShootFlightAction(SlotPlayer *object, ShootLaunch *actionArgument);

struct PowerBoundsSet;

extern const s32 gStarRollSideBoundsTable[12];

extern const PowerBoundsSet gPowerBoundsSetRow4;

extern const PowerBoundsSet gPowerBoundsSetRow0;

extern const PowerBoundsSet gPowerBoundsSetRows1256;

extern const PowerBoundsSet gPowerBoundsSetRow3;

struct ShootFlightLaunchArgs;

class SpinJumpStartParams;

class JumpStartParams;

#define SLOT_PLAYER_MOVER_PUSHED_SIDE_CEILING 1

#define SLOT_PLAYER_MOVER_PUSHED_SIDE_GROUND 2

#define SLOT_PLAYER_MOVER_PUSHED_SIDE_LEFT_WALL 4

#define SLOT_PLAYER_MOVER_PUSHED_SIDE_RIGHT_WALL 8

#define SLOT_PLAYER_POWER_CHANGE_STATE_START 1

#define SLOT_PLAYER_POWER_CHANGE_STATE_SCALE 2

#define SLOT_PLAYER_POWER_CHANGE_STATE_TIMER 3

#define SLOT_PLAYER_POWER_CHANGE_STATE_GROW 4

#define SLOT_PLAYER_POWER_CHANGE_STATE_MODEL 5

#define SLOT_PLAYER_POWER_CHANGE_STATE_REVERT 6

#define SLOT_PLAYER_PIPE_RESULT_ENTRY_MASK 0xf

// Entry result for which SetSlotEntryById selects the entry.
#define SLOT_PLAYER_PIPE_RESULT_ENTRY_BY_ID 1

#define SLOT_PLAYER_PIPE_RESULT_ALONG_PATH 2

#define SLOT_PLAYER_PIPE_RESULT_TINY 0x10

#define SLOT_PLAYER_PENDING_DEATH_RISE_SOUND 4

#define SLOT_PLAYER_PENDING_DEATH_POWER_CHANGE 5

#define SLOT_PLAYER_PENDING_DEATH_UNLESS_GIANT 6

#define SLOT_PLAYER_SCALE_Y_STATE_SHRINK 2

#define SLOT_PLAYER_SWIM_STEP_WAIT 1

#define SLOT_PLAYER_SWIM_STEP_PADDLE_ONE 2

#define SLOT_PLAYER_SWIM_STEP_SWIM 3

#define SLOT_PLAYER_SWIM_STEP_PADDLE_TWO 4

#define SLOT_PLAYER_SWIM_STEP_PADDLE_CARRY 5

#define SLOT_PLAYER_MONKEY_STEP_START 1

#define SLOT_PLAYER_MONKEY_STEP_WAIT_RIGHT 2

#define SLOT_PLAYER_MONKEY_STEP_WAIT_LEFT 3

#define SLOT_PLAYER_MONKEY_STEP_RIGHT_TO_LEFT 4

#define SLOT_PLAYER_MONKEY_STEP_LEFT_TO_RIGHT 5

#define SLOT_PLAYER_TREE_STEP_START 1

#define SLOT_PLAYER_TREE_STEP_WAIT 2

#define SLOT_PLAYER_TREE_STEP_CLIMB_UP 3

#define SLOT_PLAYER_TREE_STEP_CLIMB_DOWN 4

#define SLOT_PLAYER_GROUND_STEP_STOPPED 1

#define SLOT_PLAYER_GROUND_STEP_MOVING 2

#define SLOT_PLAYER_GROUND_STEP_FACING 3

#define SLOT_PLAYER_FALL_STEP_JUMP_ANIMATION 1

#define SLOT_PLAYER_FALL_STEP_FALL_ANIMATION 2

#define SLOT_PLAYER_FALL_STEP_LANDED 3

#define SLOT_PLAYER_SPIN_JUMP_STEP_SPIN 1

#define SLOT_PLAYER_SPIN_JUMP_STEP_SPIN_TWO 2

#define SLOT_PLAYER_SPIN_JUMP_STEP_END 3

#define SLOT_PLAYER_GROUND_POUND_STEP_FLIP 1

#define SLOT_PLAYER_GROUND_POUND_STEP_HALT 2

#define SLOT_PLAYER_GROUND_POUND_STEP_DIVE 3

#define SLOT_PLAYER_GROUND_POUND_STEP_STOP 4

#define SLOT_PLAYER_GROUND_POUND_STEP_GIANT_STOP 5

// SlotPlayer.mCurrentFuncStep of AdvanceGroundPound: each call tries TryStartSquatSlipOrBlueShellSlide, and the next
// handler starts when the animation ends.
#define SLOT_PLAYER_GROUND_POUND_STEP_END 6

#define SLOT_PLAYER_POLE_STEP_GIANT_DROP 1

#define SLOT_PLAYER_POLE_STEP_RUN_RIGHT 2

#define SLOT_PLAYER_POLE_STEP_ANIMATION_END 3

#define SLOT_PLAYER_POLE_STEP_DROP_UNTIL_GROUND 4

#define SLOT_PLAYER_POLE_STEP_TREE_FACING_ANGLE 5

#define SLOT_PLAYER_POLE_STEP_GOAL_JUMP_TIMER 6

#define SLOT_PLAYER_POLE_STEP_GOAL_JUMP 7

#define SLOT_PLAYER_POLE_STEP_GOAL_JUMP_END 8

#define SLOT_PLAYER_POLE_STEP_FACING_ZERO_TIMER 9

#define SLOT_PLAYER_POLE_STEP_CAP_TIMER 10

#define SLOT_PLAYER_POLE_STEP_CAP_FIRST_PART 11

#define SLOT_PLAYER_POLE_STEP_CAP_SECOND_PART 12

#define SLOT_PLAYER_POLE_STEP_POWER_CHANGE 13

#define SLOT_PLAYER_POLE_STEP_RUN_RIGHT_TIMER 14

#define SLOT_PLAYER_POLE_STEP_RUN_MODEL_OFFSET 15

#define SLOT_PLAYER_POLE_STEP_COUNTDOWN_END 16

#define SLOT_PLAYER_POLE_STEP_DIGIT_SCORE_BURST 17

#define SLOT_PLAYER_POLE_STEP_GOAL_ANIMATION_END 18

#define SLOT_PLAYER_BOSS_KEY_STEP_LOWER_TARGET_X 1

#define SLOT_PLAYER_BOSS_KEY_STEP_TARGET_ANGLE 2

#define SLOT_PLAYER_BOSS_KEY_STEP_KEY_ANIMATION 3

#define SLOT_PLAYER_BOSS_KEY_STEP_FLAG_CLEAR 4

#define SLOT_PLAYER_BOSS_KEY_STEP_FACING_ANGLE 5

#define SLOT_PLAYER_BOSS_KEY_STEP_RUN_START 6

#define SLOT_PLAYER_BOSS_KEY_STEP_RUN_RIGHT 7

#define SLOT_PLAYER_BOSS_KEY_STEP_FIND_START 8

#define SLOT_PLAYER_BOSS_KEY_STEP_FIND_ANIMATION 9

#define SLOT_PLAYER_BOSS_KEY_STEP_FIND_LOOP 10

#define SLOT_PLAYER_BOSS_KEY_STEP_FIND_SURPRISE 11

#define SLOT_PLAYER_BOSS_KEY_STEP_B_DASH_RIGHT 12

#define SLOT_PLAYER_BOSS_KEY_STEP_RISE 13

#define SLOT_PLAYER_BOSS_KEY_STEP_FALL_ANIMATION 14

#define SLOT_PLAYER_BOSS_KEY_STEP_ESCORT_FACING 15

#define SLOT_PLAYER_BOSS_KEY_STEP_ESCORT_FRAME 16

#define SLOT_PLAYER_BOSS_KEY_STEP_ESCORT_END 17

#define SLOT_PLAYER_BOSS_KEY_STEP_SHY_ANIMATION 18

#define SLOT_PLAYER_BOSS_KEY_STEP_KISS_ANIMATION 19

#define SLOT_PLAYER_PIPE_DOWN_STEP_APPROACH_X 1

#define SLOT_PLAYER_PIPE_DOWN_STEP_APPROACH_Y 2

#define SLOT_PLAYER_PIPE_DOWN_STEP_FOLLOW_PATH 3

#define SLOT_PLAYER_PIPE_UP_STEP_APPROACH_X 1

#define SLOT_PLAYER_PIPE_UP_STEP_APPROACH_Y 2

#define SLOT_PLAYER_PIPE_UP_STEP_FOLLOW_PATH 3

#define SLOT_PLAYER_PIPE_RIGHT_STEP_APPROACH_X 1

#define SLOT_PLAYER_PIPE_RIGHT_STEP_FOLLOW_PATH 2

// SlotPlayer.mPos.z while a pipe is entered or exited.
#define SLOT_PLAYER_PIPE_POS_Z -0x80000

// SlotPlayer.mTargetRangeHalfWidth of the pipe entry approach unless the entrance result is the tiny pipe.
#define SLOT_PLAYER_PIPE_ENTER_HALF_WIDTH 0x4000

// Frames set in SlotPlayer.mInvulnerableTimer when an exit starts, unless the long exit pipe argument sets 0.
#define SLOT_PLAYER_EXIT_INVULNERABLE_TIMER 0x23

// Distance per call of the ApproachTargetPos* calls while a pipe is entered or exited.
#define SLOT_PLAYER_PIPE_DISTANCE_PER_CALL 0xc00

// Factor applied to a scale value before it is stored in SlotPlayer.mScale.
#define SLOT_PLAYER_MODEL_SCALE_FACTOR 0xe66

#define SLOT_PLAYER_PIPE_LEFT_STEP_APPROACH_X 1

#define SLOT_PLAYER_PIPE_LEFT_STEP_FOLLOW_PATH 2

#define SLOT_PLAYER_ENTER_DOOR_STEP_FACE_FIRST 1

#define SLOT_PLAYER_ENTER_DOOR_STEP_WALK_FADE 2

#define SLOT_PLAYER_ENTER_DOOR_STEP_FACE_SECOND 3

#define SLOT_PLAYER_EXIT_DOOR_STEP_FIRST 1

#define SLOT_PLAYER_EXIT_DOOR_STEP_COLOR 2

#define SLOT_PLAYER_EXIT_DOOR_STEP_SECOND 3

#define SLOT_PLAYER_BEHIND_LAYER_STEP_WAIT 1

#define SLOT_PLAYER_BEHIND_LAYER_STEP_APPROACH_Y 2

#define SLOT_PLAYER_PEA_PLANT_STEP_TIMER 1

#define SLOT_PLAYER_PEA_PLANT_STEP_POS_Y_TIMER 2

#define SLOT_PLAYER_JR_CREAR_STEP_TARGET_ANGLE 1

#define SLOT_PLAYER_JR_CREAR_STEP_ANIMATION_END 2

#define SLOT_PLAYER_JR_CREAR_STEP_GIANT_RESET 3

#define SLOT_PLAYER_JR_CREAR_STEP_POWER_CHANGE 4

#define SLOT_PLAYER_JR_CREAR_STEP_FLAG_CLEAR 5

#define SLOT_PLAYER_JR_CREAR_STEP_TIMER_FLAG_SET 6

#define SLOT_PLAYER_JR_CREAR_STEP_TIMER_SURPRISE 7

#define SLOT_PLAYER_JR_CREAR_STEP_FACING_ANGLE 8

#define SLOT_PLAYER_JR_CREAR_STEP_FACING_SIDE 9

#define SLOT_PLAYER_APPROACH_POINT_STEP_X 1

#define SLOT_PLAYER_APPROACH_POINT_STEP_ANGLE 2

#define SLOT_PLAYER_DEATH_STEP_START_TIMER 1

#define SLOT_PLAYER_DEATH_STEP_TIMER 2

#define SLOT_PLAYER_RISE_SOUND_STEP_POWER_CHANGE 1

#define SLOT_PLAYER_RISE_SOUND_STEP_START_TIMER 2

#define SLOT_PLAYER_RISE_SOUND_STEP_TIMER 3

#define SLOT_PLAYER_POWER_DEATH_STEP_CHANGE 1

#define SLOT_PLAYER_POWER_DEATH_STEP_START_TIMER 2

#define SLOT_PLAYER_POWER_DEATH_STEP_TIMER 3

// Values of mActionFuncStep in the entrance setup action. FADE_IN requests the fade in once the setup is done.
#define SLOT_PLAYER_ENTRANCE_SETUP_FADE_OUT 1

#define SLOT_PLAYER_ENTRANCE_SETUP_BY_TYPE 2

#define SLOT_PLAYER_ENTRANCE_SETUP_FADE_IN 3

#define SLOT_PLAYER_ENTRANCE_SETUP_START_ACTION 4

#define SLOT_PLAYER_KNOCK_STEP_FRAME_LIMIT 1

#define SLOT_PLAYER_KNOCK_STEP_GROUND_SLOW 2

#define SLOT_PLAYER_KNOCK_LIGHT_STEP_FRAME_LIMIT 1

#define SLOT_PLAYER_KNOCK_LIGHT_STEP_GROUND_SLOW 2

#define SLOT_PLAYER_KNOCK_LIGHT_STEP_END 3

#define SLOT_PLAYER_KNOCK_HEAVY_STEP_FRAME_LIMIT 1

#define SLOT_PLAYER_KNOCK_HEAVY_STEP_GROUND_SLOW 2

#define SLOT_PLAYER_KNOCK_HEAVY_STEP_END 3

#define SLOT_PLAYER_BURIED_STEP_ANIMATION_END 1

#define SLOT_PLAYER_BURIED_STEP_COUNTDOWN 2

// Values of mCurrentFuncStep in AdvanceShootFlight.
#define SLOT_PLAYER_SHOOT_FLIGHT_LANDING 1

#define SLOT_PLAYER_SHOOT_FLIGHT_JUMP_OR_SWIM 2

// Values of mActionFuncStep in AdvanceShootFlightAction; steps 1 and 2 have no name.
#define SLOT_PLAYER_SHOOT_ACTION_EMITTER_SOUND 3

#define SLOT_PLAYER_SHOOT_ACTION_FADE_OUT 4

#define SLOT_PLAYER_START_EXIT_PIPE_DOWN 2

#define SLOT_PLAYER_START_EXIT_PIPE_LEFT 3

#define SLOT_PLAYER_START_EXIT_PIPE_RIGHT 4

#define SLOT_PLAYER_START_EXIT_FIRST_DOOR 5

#define SLOT_PLAYER_START_ENTRANCE_BEHIND_LAYER 12

#define SLOT_PLAYER_START_ENTRANCE_RISE 13

#define SLOT_PLAYER_START_EXIT_WITHOUT_DOOR 14

#define SLOT_PLAYER_START_EXIT_SECOND_DOOR 15

#define SLOT_PLAYER_START_PEA_PLANT_ENTRANCE 16

#define SLOT_PLAYER_START_EXIT_PIPE_UP_SHORT 17

#define SLOT_PLAYER_START_EXIT_PIPE_DOWN_SHORT 18

#define SLOT_PLAYER_START_EXIT_PIPE_LEFT_SHORT 19

#define SLOT_PLAYER_START_EXIT_PIPE_RIGHT_SHORT 20

#define SLOT_PLAYER_START_FALL 6

#define SLOT_PLAYER_START_GROUND_POUND 7

#define SLOT_PLAYER_START_SHELL_SLIDE_OR_SLIP 8

#define SLOT_PLAYER_START_SWIM 9

// Second argument of SetActionFunc for the exit pipe actions: 0 from StartExitPipeUp, StartExitPipeDown,
// StartExitPipeLeft and StartExitPipeRight. LONG is the long exit that sets no invulnerable timer; SHORT is the short
// exit that sets SLOT_PLAYER_EXIT_INVULNERABLE_TIMER; other values are the long exit with the timer.
#define SLOT_PLAYER_EXIT_PIPE_ARG_LONG 1

#define SLOT_PLAYER_EXIT_PIPE_ARG_SHORT 2

#define SLOT_PLAYER_E_SHOCK_STEP_COUNTDOWN 1

// AdvanceEShockThenDamage mCurrentFuncStep values that wait for the negative Y block, then start the damage animation.
#define SLOT_PLAYER_E_SHOCK_STEP_LANDING_FIRST 2

#define SLOT_PLAYER_E_SHOCK_STEP_LANDING_SECOND 3

// Values of the code argument of StartExitPipeByCode.
#define SLOT_PLAYER_EXIT_PIPE_CODE_DOWN 0

#define SLOT_PLAYER_EXIT_PIPE_CODE_RIGHT 1

#define SLOT_PLAYER_EXIT_PIPE_CODE_UP 2

#define SLOT_PLAYER_EXIT_PIPE_CODE_LEFT 3

// Values of the reactionKind argument of TryTakeDamage and TryStartDamageReaction.
#define SLOT_PLAYER_REACTION_KNOCK_BACK 1

#define SLOT_PLAYER_REACTION_DEATH_RISE_SOUND 2

#define SLOT_PLAYER_REACTION_E_SHOCK_DAMAGE 3

#define SLOT_PLAYER_REACTION_DEATH_POWER_CHANGE 4

#define SLOT_PLAYER_REACTION_DEATH 5

#define SLOT_PLAYER_REACTION_DEATH_FIXED_DEPTH 6

// Values of mActionFuncStep in the entrance place action. ENTRY_OBJECTS resets the previous view, creates the entry
// objects and requests the fade in.
#define SLOT_PLAYER_ENTRANCE_PLACE_FADE_OUT 1

#define SLOT_PLAYER_ENTRANCE_PLACE_POSITION 2

#define SLOT_PLAYER_ENTRANCE_PLACE_ENTRY_OBJECTS 3

#define SLOT_PLAYER_ENTRANCE_PLACE_START_ACTION 4

typedef BOOL (SlotPlayer::*SlotPlayerFn)(s32);
typedef void (SlotPlayer::*SlotPlayerVoidNoArgFn)();
// mActionFuncStep of AdvanceExitPipeUp, AdvanceExitPipeDown, AdvanceExitPipeLeft and AdvanceExitPipeRight.
#define SLOT_PLAYER_EXIT_PIPE_STEP_SOUND 1

#define SLOT_PLAYER_SHAPE_STEP_FADE_OUT_STARTED 1

#define SLOT_PLAYER_SHAPE_STEP_FADE_OUT_NOT_BUSY 2

// mActionFuncStep of AdvanceGoalJumpFacingZero, AdvanceGoalJumpThenSurprise and AdvanceGoalJumpFacingAim.
#define SLOT_PLAYER_GOAL_JUMP_STEP_JUMP 1

#define SLOT_PLAYER_HANG_STEP_START_ANIMATION 1

#define SLOT_PLAYER_HANG_STEP_UP_KEY_OR_WALL 2

#define SLOT_PLAYER_REVERSAL_STEP_FACING_ANGLE 1

#define SLOT_PLAYER_REVERSAL_STEP_STOPPED 2

#define SLOT_PLAYER_REVERSAL_STEP_TIMER 3

#define SLOT_PLAYER_SQUAT_STEP_ANIMATION_END 1

#define SLOT_PLAYER_STOOP_STEP_ANIMATION_END 1

#define SLOT_PLAYER_SLIP_STEP_SLIP_ANIMATION 1

// mCurrentFuncStep of AdvanceNetOrPeaPlantMove and AdvanceNetOrPeaPlantWaitAnimation.
#define SLOT_PLAYER_NET_OR_PEA_STEP_PLANT_START 1

#define SLOT_PLAYER_APPROACH_TARGET_POS_STEP_X 1

// Values of SlotPlayer.mJumpStage: the position in the chain of jumps; IncrementJumpStage wraps after the third.
#define SLOT_PLAYER_JUMP_STAGE_FIRST 0

#define SLOT_PLAYER_JUMP_STAGE_SECOND 1

#define SLOT_PLAYER_JUMP_STAGE_THIRD 2

// Values of SlotPlayer.mJumpKind, the column of the jump animation tables; RefreshJumpChain resets it to the default.
#define SLOT_PLAYER_JUMP_KIND_DEFAULT 0

// Set by StartJumpAfterContact and ResolveSlotObjectContact.
#define SLOT_PLAYER_JUMP_KIND_AFTER_CONTACT 4

// Frames loaded in SlotPlayer.mPowerChangeTimer by StartPowerChange and StartPowerScale.
#define SLOT_PLAYER_POWER_CHANGE_FRAMES 60

// Frames loaded in SlotPlayer.mPowerChangeTimer by StartPowerModelChange.
#define SLOT_PLAYER_POWER_MODEL_CHANGE_FRAMES 40

// Frames loaded in SlotPlayer.mSecondInvulnerableTimer when the power change timer ends.
#define SLOT_PLAYER_POWER_CHANGE_SECOND_TIMER 8

// Frames loaded in SlotPlayer.mInvulnerableTimer after a power is lost.
#define SLOT_PLAYER_POWER_LOSS_INVULNERABLE 127

// Frames loaded in SlotPlayer.mInvulnerableTimer by AdvanceKnockBack, AdvanceKnockBackLight and AdvanceKnockBackHeavy.
#define SLOT_PLAYER_KNOCK_INVULNERABLE_FRAMES 60

#define SLOT_PLAYER_KNOCK_END_TIMER_FRAMES 60

#define SLOT_PLAYER_KNOCK_HEAVY_SECOND_TIMER 2

#define SLOT_PLAYER_SHOOT_FLIGHT_SECOND_TIMER 16

#define SLOT_PLAYER_SHOOT_FLIGHT_NO_GIVE_FRAMES 16

#define SLOT_PLAYER_DEFAULT_ACTION_DELAY_FRAMES 8

#define SLOT_PLAYER_DEFAULT_ACTION_FRAMES 15

// Limit of SlotPlayer.mLeftKeyFrames and mRightKeyFrames; a pipe is entered at the limit.
#define SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT 10

// Limit of SlotPlayer.mDownKeyFrames.
#define SLOT_PLAYER_DOWN_KEY_FRAMES_LIMIT 4

#define SLOT_PLAYER_GOAL_POLE_RUN_FRAMES 80

#define SLOT_PLAYER_GOAL_POLE_DIGIT_BURST_FRAMES 28

#define SLOT_PLAYER_FLAG_CLEAR_FRAMES 8

#define SLOT_PLAYER_LINE_ATTACH_FRAMES 8

#define SLOT_PLAYER_JUMP_CHAIN_FRAMES 8

// Frames loaded in SlotPlayer.mWallJumpLeftTimer and mWallJumpRightTimer.
#define SLOT_PLAYER_WALL_JUMP_FRAMES 16

#define SLOT_PLAYER_WALL_JUMP_REPEAT_FRAMES 16

// SlotPlayer.mWallContactFrames at which the push action starts.
#define SLOT_PLAYER_WALL_CONTACT_PUSH_FRAMES 60

#define SLOT_PLAYER_INPUT_LOCK_FRAMES 30

#define SLOT_PLAYER_NO_GRAVITY_FRAMES 10

#define SLOT_PLAYER_TREE_CLIMB_END_FRAMES 5

#define SLOT_PLAYER_SPEED_LIMIT_FRAMES 4

#define SLOT_PLAYER_END_CHECK_DELAY_FRAMES 9

#define SLOT_PLAYER_GROUND_CONTACT_FRAMES 4

#define SLOT_PLAYER_EMITTER_TIMER_FRAMES 30

#define SLOT_PLAYER_CENTER_TRANSIENT_FRAMES 4

#define SLOT_PLAYER_RUN_DOWN_FRAMES 10

class SlotPlayer : public SlotPlayerState {
public:
    SlotPlayer();
    virtual ~SlotPlayer();
    static void ResolveSlotObjectContact(Collider *self, Collider *otherCollider);
    BOOL TryStartBlockedWithAnimation(s32 actionArgument);
    virtual s32 TryInitOnCreate();
    virtual void SetPosX(s32 posX);
    virtual void AddPosX(s32 offsetX);
    virtual void RefreshContactFlags(BOOL checkCrushAndDepth);
    virtual BOOL Release();
    virtual void NotifyEndRequested();
    virtual BOOL DrawObject();
    void DrawModel(BOOL drawFlag);
    void DrawModelWithViewFlag();
    void StartSoundByPower();
    void ClearAngleRecords();
    BOOL RefreshCarryAnimationBlend();
    virtual BOOL AdvanceOnExecute();
    void UpdateAimAngle();
    void AdvanceInputFrameCounters();
    void AdvanceScaleYState();
    void AddCenterTransient();
    void CreateTrackedEmittersAtCenter();
    void CreateEmittersAtTwoJoints();
    void CreateRandomEmitterRowAtPoint(Vector *emitterPos);
    void CreateSingleEmitterAtBody();
    void CreateManyEmittersAtBody();
    void CreateEmitterByPower();
    void CreateTrackedEmittersByPower();
    void CreateSpinJumpEmitterPair();
    void CreateTrackedEmitterByFacing(Vector *emitterPos, s32 facingIndex);
    void CreateTripleEmittersByFacing(Vector *emitterPos, s32 facingIndex);
    void CreateEmitterPairAtPoint(Vector *emitterPos);
    void CreateTrackedEmittersLeft();
    void CreateTrackedEmittersRight();
    void CreateTrackedEmittersBySpeedSign();
    void CreateEmittersByContactAndSurface();
    BOOL DoesAnimationReachListedFrame();
    void CreateCenterEmitters();
    void CreateTrackedEmitterAtBody();
    void NopSlotPlayer();
    void CreateEmittersOnSurfaceBitFlip();
    void NopBeforeLifeRemovedReset();
    void CreateEmitterPairWhenSurfaceIsFar();
    void CreateEmitterPairAtCenterHeight();
    void CreateEmitterPairWhenBelowSurface();
    void CreateEmitterPairAtBody();
    void CreateEmittersByGiantUnlessSurface();
    void CreateEmitterUnlessSurfaceBit();
    void CreateEmitterUnlessContactBits();
    void CreateSingleEmitterBySpeedSign();
    void CreateTrackedEmitterPair();
    void CreateTripleEmittersBySpeedSign();
    void CreatePairEmittersBySpeedSign();
    void AdvanceEmitterTimers();
    BOOL AdvanceSlotTimersAndBlink();
    void ScanSecondColliderOnOtherDepth();
    void ScanSecondColliderOnPlayerDepth();
    void RefreshDepthFiltersAndAddCollider();
    BOOL TryStartTimeUp();
    void RefreshSurfaceFlagsAndClearBit();
    void ResetState();
    void RefreshPosZFromRotationAngle();
    void UpdatePosZUnlessFlagged();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void AdvanceAfterMoveFunc();
    void SetAfterMoveFunc(SlotPlayerVoidNoArgFn afterMoveFunc);
    void AdvanceTargetSpeedFunc();
    void SetTargetSpeedFunc(SlotPlayerVoidNoArgFn targetSpeedFunc);
    void UpdateFacingAndAdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(SlotPlayerFn newFunc, s32 funcArgument);
    BOOL TryStartSlip();
    BOOL TryStartTransitionFromGround();
    BOOL TryStartSquatSlipOrBlueShellSlide(s32 funcArgument);
    BOOL TryStartJumpOrSwimStroke();
    BOOL TryStartAddProjectile();
    BOOL TryStartSwim();
    BOOL TryStartNetPeaPlantTreeClimbOrJump();
    BOOL TryStartWallSlideOrJump();
    BOOL TryStartHandlerAfterWallContact();
    BOOL IsDirectionIntoWallContact();
    BOOL TryStartJump();
    BOOL TryStartPendingDamage();
    void StartFirstApplicableHandler();
    BOOL TryApplyBlueShellSlideSpeed(s32 moveSpeed, s32 enableKindTwoBranch);
    BOOL TryTakeCrushDamageAtRightWall();
    BOOL TryResistCrushAtRightWall();
    BOOL TryTakeCrushDamageAtLeftWall();
    BOOL TryResistCrushAtLeftWall();
    BOOL TryTakeCrushDamageOnGround();
    BOOL TryResistCrushOnGround();
    BOOL TryTakeCrushDamageAtCeiling();
    BOOL TryResistCrushAtCeiling();
    void ClearColorTimerAndResetColors();
    BOOL TryResistCrush();
    virtual void StartEmitterTimer();
    virtual Vector GetPositionWithHeightOffset();
    virtual BOOL TrySwitchPowerAtOnce(s32 power);
    virtual BOOL TryEnterStruggleState();
    virtual void RefreshSpeedTables(u8 speedTableIndex);
    virtual BOOL TryEnterCapturedState();
    virtual BOOL func_v63();
    virtual void StartApproachTargetPosBelow(Vector *targetPos);
    virtual void StartApproachTargetPosVerticalOnly(Vector *targetPos);
    virtual void StartApproachTargetPosAndFlag(Vector *targetPos);
    virtual BOOL TryClaimForApproach();
    BOOL IsFreeForApproach();
    virtual BOOL IsUpKeyDownInGroundMove();
    virtual void SetDrivenPosXAndAnglePerCall(s32 drivenPosX, s16 drivenAnglePerCall);
    virtual void StartApproachTargetPosAndColor(Vector *targetPos);
    virtual void StartStopInPlaceAction();
    virtual Vector GetAttachPosition();
    virtual void SetApproachPoint(s32 posX, s32 posY, s32 posZ);
    virtual void StartApproachPoint(s32 startWhenZero);
    virtual BOOL RequestStop();
    virtual BOOL RequestStopAndFaceToward(s32 facePosX);
    virtual BOOL EnterDefaultAction();
    virtual void SetFactorAnglesAndPosition(s32 drawScaleFactor, Rotation *rotation, Vector *pos);
    BOOL TryForceSwim();
    virtual BOOL TryEnterInertAction(s32 actionArgument);
    virtual BOOL TryShrinkScaleY();
    virtual void EaseTowardPointAndFace(Vector *targetPos, s16 angleY, u8 facing);
    void AdvanceMovement();
    void RefreshSlopeFollowAndContactFlags(s32 allowFollow);
    void ReduceMoveSpeedBySurfaceSpeed();
    void RefreshSurfaceFlags();
    void FlagTinyOutsideWater();
    void RemoveLifeAndStartAction();
    void StartDeathAtFixedDepthBelowView();
    void ApproachSlopeTilt();
    virtual BOOL TryEnterGroundedState();
    void FlagSelfAndOtherSlotObject();
    void SetTargetPosAndFlag(Vector *point);
    virtual BOOL IsFreeOfPinnedStates();
    virtual BOOL TryKnockBackLight(PlaneVector *knockBackVector);
    virtual BOOL TryKnockBackHeavy(PlaneVector *knockBackVector, s32 losesUpToThreeCoins);
    virtual BOOL KnockBackOrNudgeHeavy(PlaneVector *knockBackVector);
    virtual BOOL KnockBackOrNudgeLight(PlaneVector *knockBackVector);
    virtual BOOL StartSquatOrClearUpwardSpeed();
    virtual BOOL TryTakeDamage(ColliderObject *other, s32 knockBackSpeedX, u32 knockBackSpeedY, s32 reactionKind);
    BOOL TryStartDamageReaction(ColliderObject *other, s32 knockBackSpeedX, s32 knockBackSpeedY, s32 reactionKind);
    void UnlinkObjectIfLinked();
    void UnlinkObject();
    BOOL StartKnockBack(ColliderObject *other, s32 knockBackSpeedX, s32 knockBackSpeedY);
    void RequestPowerOneForListedPowers();
    void ClearRideIdAndFlag();
    virtual BOOL TryEnterGuidedByObjectState();
    virtual BOOL TryEnterGuidedThenPrevFuncState();
    BOOL TryStartSpinJumpWithSound();
    virtual BOOL TryForceJumpWithSpeed(s32 jumpSpeed);
    BOOL TryStartJumpWithSpeed(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain, s8 jumpKind);
    BOOL TryJumpWithSpeedKeepingShell(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain, s8 jumpKind);
    virtual BOOL TryJumpWithSpeed(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain, s8 jumpKind);
    virtual BOOL TryJumpWithSpeedAndTimer(s32 jumpSpeed, s16 noGravityFrames, u8 inputLockFrames, u8 soundFlag,
                                          u8 refreshChain, s8 jumpKind);
    virtual BOOL TryEnterAttachedState();
    virtual BOOL TryLaunchFromCarriedState(ReactiveObject *reactiveObject, s32 speed, s32 firstAngle, s16 facingAngle,
                                           s32 useShootFlight, s32 unreadWord, s16 verticalHoldFrameCount);
    void PlaceAtOffsetFromPointWithAngles(Vector *anchorPoint, s32 firstAngle, s16 facingAngle);
    virtual BOOL TryUnlinkFromMonkeyWait();
    virtual BOOL TryEnterCarriedStateAtPoint(ReactiveObject *objectToLink, Vector *anchorPoint, s32 firstAngle,
                                             s16 facingAngle);
    virtual BOOL TryUnlinkFromZeroAnimation();
    virtual BOOL TryLinkObjectToMonkeyWait(ReactiveObject *objectToLink);
    virtual BOOL TryCarryObject(ColliderObject *objectToCarry);
    virtual BOOL TryLinkObjectToZeroAnimation(ReactiveObject *objectToLink);
    s32 AdvanceFacingAngleToward(s32 targetAngle, s32 rate);
    void UpdateGravity();
    void UpdateGravityByFallLimit();
    void UpdateGravityInAir();
    void UpdateGravityBySlowFall();
    void UpdateGravityByFallBand();
    void UpdateGravityByRiseBands();
    void UpdateGravityByFastRise();
    void UpdateGravityByRiseOrFall();
    void UpdateTargetVerticalSpeed();
    void UpdateTargetSpeedToMaximum();
    void UpdateTargetSpeed();
    void UpdateTargetSpeedWithLimits();
    void ReduceSpeedToLimit(s32 limit);
    void UpdateTargetSpeedByDirectionTable();
    void ClearTargetSpeed();
    void UpdateTargetSpeedInAir();
    void AdvanceTargetSpeedScaledByInput();
    void AdvanceTargetSpeedFromInput();
    void SetAccelerationFromTable();
    void UpdateAcceleration();
    void UpdateAccelerationInAir();
    void ScaleAccelerationBySpeedSigns();
    void UpdateAccelerationOnGround();
    void UpdateAccelerationByAnimation();
    void UpdateAccelerationByInput(s32 useSpeedTable);
    void UpdateAccelerationBySpeed();
    void AdvanceVelocityAlongAngle();
    s32 ComputeCappedAngle();
    void RefreshCollidersByAnimation(s32 approachKind);
    void RefreshColliderFromPowerTable();
    void RefreshFromPowerTable();
    void AcceptVelocityYUnlessGuided(s32 verticalSpeed);
    void AcceptSpeedInsideTarget(s32 newSpeed);
    BOOL ClampPosXToBounds();
    void AdvanceVelocity();
    void SetNopContactCallback();
    BOOL ResolveContactByPower(SlotPlayer *other, s32 *colliderEntryPtr);
    BOOL ResolveContactWhenRegular(SlotPlayer *other, s32 *colliderEntryPtr);
    BOOL ResolveContactWhenTiny(SlotPlayer *other, s32 *colliderEntryPtr);
    BOOL TryResolveContactByInvincibility(SlotPlayer *other, s32 *colliderEntryPtr);
    BOOL ResolveContactWhenGiant(SlotPlayer *other, s32 *colliderEntryPtr);
    BOOL IsDiveState();
    void DamageOtherAndReverseSpeed(SlotPlayer *other, s32 unusedShoveSpeed);
    void ShoveOtherUnlessSelfSlides(SlotPlayer *other, s32 *colliderEntryPtr);
    void ShoveSelfUnlessOtherSlides(SlotPlayer *other, s32 *colliderEntryPtr);
    void ShoveSelfAndStartOtherJump(SlotPlayer *other, s32 *colliderEntryPtr);
    void ShoveOtherAndStartOwnJump(SlotPlayer *other, s32 *colliderEntryPtr);
    void ShoveOppositeSign(s32 *colliderEntryPtr, s32 shoveArgument);
    void ShoveSameSign(s32 *colliderEntryPtr, s32 shoveArgument);
    void ShoveBothOpposite(SlotPlayer *other, s32 *colliderEntryPtr);
    void ShoveWithSpeedX(s32 *speedPtr, s32 shoveArgument, s32 createEmitters);
    void StartJumpAfterContact(s32 *speedPtr);
    s32 ComputeContactSide(SlotPlayer *other);
    BOOL AdvanceTreeClimb(s32 funcArgument);
    BOOL AdvanceFacingAngleToOpposite();
    void AdvanceTreeClimbDownStep();
    void StartTreeClimbDownStep();
    void AdvanceTreeClimbUpStep();
    void StartTreeClimbUpStep();
    void AdvanceTreeWaitStep();
    void StartTreeWaitStep();
    void AdvanceTreeStartStep();
    void StartTreeStartWithGravity();
    BOOL AdvanceTreeOrRopeClimb(s32 funcArgument);
    BOOL AdvanceRotationToFacingLimit();
    BOOL AdvanceTreeOrRopeClimbDownStep();
    void StartTreeClimbDownAnimation();
    void AdvanceTreeOrRopeClimbUpStep();
    void StartTreeClimbUpAnimation();
    BOOL AdvanceTreeOrRopeWaitStep();
    void StartTreeWaitOrRopeSwing();
    void AdvanceTreeStartUntilAnimationEnd();
    void StartTreeStartAnimationAndFlag();
    void StartSoundAtFrameZeroAndTen();
    BOOL AdvanceMonkey(s32 funcArgument);
    void AdvanceMonkeyLeftToRightStep(s32 horizontalDownBits);
    void StartMonkeyLeftToRightAnimation();
    void AdvanceMonkeyRightToLeftStep(s32 horizontalDownBits);
    void StartMonkeyRightToLeftAnimation();
    void RefreshMonkeyMoveSpeed();
    void AdvanceMonkeyWaitLeftStep(s32 horizontalDownBits);
    void StartMonkeyWaitLeftAnimation();
    void AdvanceMonkeyWaitRightStep(s32 horizontalDownBits);
    void StartMonkeyWaitRightAnimation();
    void AdvanceMonkeyStartStep(s32 horizontalDownBits);
    void StartMonkeyStartAnimation();
    BOOL AdvanceApproachTargetVerticalOnly(s32 funcArgument);
    BOOL AdvanceApproachTargetPosAndFlag(s32 funcArgument);
    BOOL AdvanceShootFlight(s32 actionArgument);
    BOOL AdvanceShootPose(s32 funcArgument);
    BOOL AdvanceMonkeyStartAndWaitRight(s32 funcArgument);
    BOOL AdvanceAnimationZeroAndSkipMovement(s32 funcArgument);
    BOOL AdvancePush(s32 unusedArgument);
    BOOL AdvanceNetAttack(s32 funcArgument);
    BOOL AdvanceNetOrPeaPlantWaitAnimation(s32 funcArgument);
    void StartNetOrPeaPlantWaitAnimation();
    BOOL AdvanceNetOrPeaPlantMove(s32 funcArgument);
    void RefreshNotTinyFlag();
    void StartSoundByBodyOnNetAtFrames(s32 tableIndex);
    void StartSoundByBodyOnNet();
    void StopRotationAroundPoint(s32 angleOffset);
    void PlaceAtPositionWithAngle(s32 angleOffset, s32 drawScaleFactor, Vector *newPosition);
    void PlaceRotatedAroundCenter(s32 angleOffset, s32 drawScaleFactor, s32 modelVerticalOffset);
    BOOL StartRotationAroundPoint(Vector *center);
    BOOL IsNetOrPeaPlantWaitElseSetFlag();
    BOOL AdvanceSwim(s32 funcArgument);
    void CreateSurfaceEmitters();
    BOOL IsBlockedAboveAlongSpan();
    void StartPaddleCarryAnimationOnce();
    void StartPaddleTwoAnimation();
    void StartSwimAnimation(s32 blendFlag);
    void StartPaddleStroke(s32 blendFlag);
    void StartSwimWaitAnimation(s32 blendFlag);
    void PlaceAtSlotObject();
    BOOL AdvanceCarryThrow(s32 unusedArgument);
    BOOL AdvancePaddleCarry(s32 funcArgument);
    BOOL AdvanceCarryStart(s32 funcArgument);
    BOOL TryStartCarryThrow();
    void LinkObjectAndStartCarry(ColliderObject *linkTarget, s32 carryMode);
    void StartSwimOrGroundHandler();
    BOOL AdvanceSlip(s32 funcArgument);
    void StartSlipedAnimation();
    BOOL IsLeftRightOrUpKeyDownOnGround();
    s32 ComputeInputDirectionSpeed(s32 unusedArgument);
    void StartSequenceForCurrentSlot(s32 sequenceId);
    BOOL AdvanceBuriedDamage(s32 unusedArgument);
    BOOL AdvanceBuried(s32 unusedArgument);
    BOOL AdvanceEShockUntilFlagClear(s32 unusedArgument);
    BOOL AdvanceEShockThenTiny(s32 unusedArgument);
    BOOL AdvanceEShockThenDamage(s32 unusedArgument);
    BOOL AdvanceGuidedThenPrevFunc(s32 funcArgument);
    BOOL AdvanceGuidedThenSpinJump(s32 funcArgument);
    BOOL AdvanceKnockBackHeavy(s32 recordArgument);
    BOOL AdvanceKnockBackLight(s32 recordArgument);
    BOOL AdvanceSquatStoopThenRise(s32 unusedArgument);
    BOOL AdvanceAddProjectile(s32 unusedArgument);
    BOOL TryJumpFromGround();
    BOOL AdvanceBlueShellSlide(s32 unusedArgument);
    void LaunchJumpFromGround();
    void FinishBlueShellSlide();
    void RefreshBlueShellSlideTargetSpeed();
    s32 ComputeBlueShellSlideTargetSpeed();
    BOOL AdvanceSquat(s32 startVariant);
    BOOL TryStartSlipOnSlideSlope();
    BOOL StartSquatJumpOrSwim();
    void StartSquatRise();
    void ReadTileBitsAlongScaledSpan();
    BOOL AdvanceGroundPound(s32 startsAtHalt);
    void RefreshGroundPoundFallFlag();
    BOOL StopGroundPoundDive();
    void RefreshGroundPoundStopAnimation();
    void StartGroundPoundDive();
    BOOL StartGroundPoundHalt();
    void StartGroundPoundFlip();
    BOOL AdvanceWallJump(s32 funcArgument);
    BOOL AdvanceWallSlide(s32 funcArgument);
    BOOL AdvanceFallLandedStep();
    BOOL TryLandFromFall();
    void AdvanceToFallStep();
    BOOL TryStartMonkeyOrGroundPound();
    void StartFacingReversalOrGroundMove(s32 blendFlag);
    void StartFallAnimation();
    void ApproachFacingAngleUnlessJumpFlag();
    void AddSurfaceSpeedToMoveSpeed();
    void RefreshFacingAngleOrZero();
    void StartJumpAnimation(u8 withSound);
    void RefreshJumpVelocityY();
    s32 ComputeJumpSpeed();
    s32 ComputeContactJumpSpeed();
    void IncrementJumpStage();
    void RefreshJumpChain(u8 refreshChain, s8 jumpKind);
    BOOL TryStartJumpOnGroundContact();
    BOOL AdvanceFacingReversal(s32 handlerArgument);
    void SetFacingAngleFromTable();
    BOOL ApproachFacingAngle(s32 useFixedTable);
    BOOL AdvanceHang(s32 funcArgument);
    void StartHangAnimationBySpeedSign();
    BOOL AdvanceWallWalk(s32 handlerArgument);
    void StartWallAnimationBySpeedSign();
    void StartSoundAtAnimationFrameOne();
    BOOL AdvanceSlopeRotation(s32 funcArgument);
    BOOL AdvanceGroundMove(s32 funcArgument);
    void AdvanceAnimationWithRopeWalkSound();
    void AdvanceFacingThenGroundStep();
    BOOL AdvanceGroundMoving();
    void EnterGroundMovingStep();
    void AdvanceGroundStopped();
    void EnterGroundStoppedStep();
    void EnterGroundStepBySpeed(s32 blendFlag);
    BOOL AdvanceFacingWhenStopped(s32 useFixedTable);
    void AdvanceRotationAndRefreshFacing();
    void RefreshMoveAnimationResettingFrame(s32 blendFlag);
    void RefreshMoveAnimation(s32 blendFlag, s32 chooseByKeysWhenStopped);
    void StartWalkRunOrWaitAnimation(s32 blendFlag, s32 animationSpeed);
    void StartBigWalkOrBigWaitAnimation(s32 blendFlag, s32 animationSpeed);
    void StartBigWalkAnimation(s32 animationSpeed);
    BOOL AdvanceLowerAndMoveToTargetX();
    BOOL AdvanceBDashToRight();
    void StartBDashToRight();
    void StartBDashAnimation();
    void StartFindSurpriseAnimation();
    void StartFindLoopAnimation();
    void StartFindAnimation();
    BOOL AdvanceDeathRiseAndFall();
    void StartDeathRise(s32 useFireJump);
    BOOL NopAlwaysTrue();
    void StartDeadPose();
    BOOL FollowPath(u16 *pointBitsOut);
    void StartMoveToFirstPathPoint();
    BOOL ApproachTargetPosYWithOffset(s32 distancePerCall, s32 heightOffset);
    BOOL ApproachTargetPosXWithinRange(s32 distancePerCall, s32 rangeHalfWidth);
    BOOL ApproachTargetPosX(s32 distancePerCall);
    BOOL AdvanceRunToRight(s32 isBlueShell);
    void StartRunToRight(s32 isBlueShell);
    void StartRunOrShellInAnimation(s32 isBlueShell);
    BOOL IsMKissAnimationAtEndWrapper();
    void StartMKissAnimation();
    BOOL IsMShyAnimationAtEndWrapper();
    void StartMShyAnimation();
    BOOL AdvanceMEscortAnimation();
    void StartMEscortAnimation();
    void StartMFallWaitAnimation();
    void StartJrCrearAnimationAndSound();
    void StartBossKeyGetAnimationAndSound();
    BOOL IsBigGoalAnimationAtEndWrapper();
    void StartBigGoalAnimationAndSound();
    BOOL AdvanceGoalPutonCapFirstPart();
    BOOL AdvanceGoalPutonCapSecondPart();
    void StartGoalPutonCap();
    BOOL AdvanceFacingAngleToZero();
    BOOL IsGoalJumpEdAnimationAtEndWrapper();
    void StartGoalJumpEdAnimation();
    BOOL AdvanceGoalJump();
    void StartGoalJump();
    BOOL DecrementTimer();
    BOOL AdvanceTreeWaitFacingAngle();
    void StartTreeWait();
    BOOL AdvanceDropUntilGroundContact();
    void StartTreePose();
    BOOL IsAnimationAtEndWrapper();
    void StartTreeStartAtTargetPosX();
    void StartAnimationZeroAndClearSpeeds();
    BOOL AdvanceRiseUntilFalling(s32 isContactRefreshEnabled);
    void StartRiseWithMoveSpeed();
    void StartRiseWithSpeed(s32 speed);
    BOOL AdvanceLowerToPointY();
    void StartJumpWithDepthVelocity();
    BOOL AdvanceAngleToTarget();
    void SetupAngleTargetByApproachDepth();
    BOOL AdvanceApproachPointX();
    void StartApproachPointX();
    void StartFootstepSoundBySurface();
    BOOL AdvanceEntranceSetupAndStart(s32 funcArgument);
    BOOL AdvancePlaceAtEntrance(s32 flag);
    BOOL AdvanceCoopReturn(s32 unused);  // PORT: coop, core/coop/coop_player.cpp
    BOOL AdvanceCoopCarried(s32 unused);  // PORT: coop
    void SetupByEntranceType(u8 entranceType);
    void StartActionByEntranceType(u8 entranceType);
    void StartAnimationByEntranceType(s32 entranceType);
    void StartEntranceOrEndLevel(s32 unusedValue);
    BOOL AdvanceDeathAtFixedDepth(s32 funcArgument);
    BOOL AdvanceDeathAfterPowerChange(s32 funcArgument);
    BOOL AdvanceDeathRiseWithSound(s32 funcArgument);
    BOOL AdvanceDeath(s32 flag);
    void StartDeath();
    BOOL AdvanceApproachPointAction(s32 funcArgument);
    BOOL AdvanceStoppedAnimation(s32 funcArgument);
    BOOL AdvanceStoppedFacing(s32 funcArgument);
    BOOL AdvanceBlockedWithAnimation(s32 funcArgument);
    BOOL AdvanceBossKeyGetEscortShyKiss(s32 funcArgument);
    BOOL AdvanceGoalJumpFacingAim(s32 funcArgument);
    BOOL AdvanceGoalJumpThenSurprise(s32 funcArgument);
    BOOL AdvanceGoalJumpFacingZero(s32 funcArgument);
    BOOL AdvanceJrCrearPowerChangeSurprise(s32 funcArgument);
    BOOL AdvanceBlockedWithoutAnimation(s32 funcArgument);
    BOOL AdvanceBlockedThenCreateRoundBanner(s32 funcArgument);
    BOOL AdvanceTimeUp(s32 funcArgument);
    BOOL AdvanceBlockedThenStoreShapeIndex(s32 funcArgument);
    BOOL AdvanceGoalPole(s32 funcArgument);
    void StartTimerDigitCelebration();
    void CreateTimerDigitScoreBurst();
    s32 StartSequenceByTimerDigits();
    BOOL AdvancePeaPlantEntrance(s32 funcArgument);
    void SetupPeaPlantEntrance();
    BOOL AdvanceEntranceRise(s32 funcArgument);
    void SetupEntranceRise();
    BOOL AdvanceStopThenEntranceOrEndLevel(s32 funcArgument);
    BOOL AdvanceEntranceBehindLayer(s32 funcArgument);
    void StopAndPlaceBehindLayer();
    BOOL AdvanceExitDoor(s32 kind);
    void SetupExitSecondDoor();
    void SetupExitWithoutDoor();
    void SetupExitFirstDoor();
    void SetupExitDoorBlackout();
    BOOL AdvanceEnterDoor(s32 kind);
    void AdvanceDoorSecondAnimationStep();
    void AdvanceDoorWalkAndFade();
    void AdvanceDoorFirstAnimationStep();
    void StartEnterDoor(s32 kind);
    BOOL AdvanceExitPipeRight(s32 kind);
    void SetupExitPipeRight();
    BOOL AdvanceEnterPipeLeftAlongPath(s32 funcArgument);
    BOOL AdvanceEnterPipeLeft(s32 funcArgument);
    BOOL AdvanceExitPipeLeft(s32 kind);
    void SetupExitPipeLeft();
    BOOL AdvanceEnterPipeRightAlongPath(s32 funcArgument);
    BOOL AdvanceEnterPipeRight(s32 funcArgument);
    BOOL AdvanceExitPipeDown(s32 kind);
    void SetupExitPipeDown();
    BOOL AdvanceEnterPipeUpAlongPath(s32 funcArgument);
    BOOL AdvanceEnterPipeUp(s32 funcArgument);
    BOOL AdvanceExitPipeUp(s32 kind);
    void SetupExitPipeUp();
    BOOL AdvanceEnterPipeDownAlongPath(s32 kind);
    BOOL AdvanceEnterPipeDown(s32 funcArgument);
    void StartExitPipeByCode(u16 code);
    BOOL AdvanceDefaultAction(s32 funcArgument);
    void ResetColorsAndRequestPowerChange();
    BOOL TryStartBlockedWithoutAnimation();
    BOOL TryStartBlockedThenRoundBanner();
    BOOL AdvanceActionFuncOrDefault(s32 funcArgument);
    BOOL SetActionFunc(SlotPlayerFn newFunc, s32 funcArgument);
    BOOL AdvanceFall(s32 jumpParams);
    BOOL AdvanceSpinJump(s32 spinJumpParams);
    BOOL AdvanceKnockBack(s32 recordArgument);
    void StartDefaultActionAndJump();
    BOOL AdvanceShootFlightAction(s32 funcArgument);
    void StartDefaultThenNetOrPeaPlantMove();
    void StartDefaultActionAndFall();
    void StartDefaultActionAtDepthZero();
    void RefreshSurfaceAndCopyPrevFlags();
    void StartActionOnOtherSlots();
    void StartBlockedThenStoreShapeIndex();
    void StartApproachPointAction();
    void StartStoppedAnimation();
    void StartStoppedFacing();
    void EnterDefaultActionUnlessAlready();
    void StartBlockedWithAnimation(s32 actionArgument);
    void StartGoalJumpFacingAim();
    void StartGoalJumpSurpriseOrFacingZero(s32 selector);
    void StartPeaPlantEntrance();
    void StartEntranceRise();
    void StartEntranceBehindLayer();
    void StartExitSecondDoor();
    void StartExitWithoutDoor();
    void StartExitFirstDoor();
    void StartExitPipeRightShort();
    void StartExitPipeLeftShort();
    void StartExitPipeDownShort();
    void StartExitPipeUpShort();
    void StartExitPipeRight();
    void StartExitPipeLeft();
    void StartExitPipeDown();
    void StartExitPipeUp();
    void SwitchPowerAtOnce(s32 power);
    BOOL AdvancePowerChange();
    BOOL AdvancePowerRevert();
    void StartPowerRevert(u32 fixedFrame);
    BOOL AdvancePowerModelChange();
    void StartPowerModelChange();
    s32 RefreshPowerChangeScale();
    BOOL AdvancePowerGrow();
    void SaveAnimationAndStartPowerGrow();
    BOOL AdvancePowerChangeTimer();
    BOOL AdvancePowerScale();
    void FinishPowerScale();
    void StartPowerScale();
    BOOL StartPowerChange();
    void SkipEmitterAdvanceUnlessPowerChange();
    void FinishPowerChange();
    void TransferAnimationBetweenModels(s32 fromModel, s32 toModel);
    void TransferAnimationToPowerModel();
    void StartPowerChangeSound();
    void StartTexturePatternAnimation(s32 animationIndex);
    BOOL DoesAnimationReachFrame(s32 frame);
    s32 GetAnimationSpeed();
    void SetAnimationSpeed(s32 speed);
    s32 GetAnimationFrame();
    void SetAnimationFrame(u16 frame);
    BOOL IsAnimationAtEnd();
    void AdvanceAnimation();
    void StartSecondAnimation(s32 tableIndex);
    void RefreshExtraModelKindByAnimation();
    void StartAnm(s32 animationIndex, s32 blendFlag, s32 startFrameKind, s32 speed, u16 givenFrame);
    void SetSlotObject(s32 slotIndex);
    s32 ComputeScaleLevel();
    void LinkObject(ColliderObject *object);
    BOOL TryJumpWithSpeedAlwaysRiseBands(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain,
                                         s8 jumpKind);
    static SlotPlayerFn HandlerForGroup1(s32 use);
    static SlotPlayerVoidNoArgFn HandlerForGroup2(s32 use);
    static SlotPlayerVoidNoArgFn HandlerForGroup3(s32 use);
    static SlotPlayerVoidNoArgFn HandlerForGroup4(s32 use);
    static SlotPlayerFn HandlerForGroup5(s32 use);
    static SlotPlayerVoidNoArgFn AdvanceTargetSpeedScaledByInputFunc();
    static SlotPlayerFn HandlerForGroup6(s32 use);
    static SlotPlayerVoidNoArgFn AdvanceTargetSpeedFromInputFunc();
    static SlotPlayerFn HandlerForGroup7(s32 use);
    static SlotPlayerVoidNoArgFn HandlerForGroup8(s32 use);
    static SlotPlayerFn HandlerForGroup9(s32 use);
    static SlotPlayerVoidNoArgFn UpdateTargetSpeedInAirFunc();
    static SlotPlayerFn HandlerForGroup10(s32 use);
    static SlotPlayerVoidNoArgFn HandlerForGroup11(s32 use);
    static SlotPlayerFn HandlerForGroup12(s32 use);
    static SlotPlayerFn HandlerForGroup13(s32 use);
    SlotPlayerFn AdvanceFall31Func();  // PORT: by value, was a reference to a temporary
    static SlotPlayerFn HandlerForGroup14(s32 use);
    static SlotPlayerFn HandlerForGroup15(s32 use);

    /* 814 */ Collider mSecondCollider;
    /* 8c4 */ LineRider mLineRider;
    /* 8e0 */ ApproachPoint mApproachPoint;
    /* 8f4 */ PathProgressTracker mPathProgressTracker;
    /* 914 */ Rotation mUnk_914;
    /* 920 */ Rotation mUnk_920;
    /* 92c */ Vector mTargetPos;
    /* 93c */ Vector mRotationCenter;
    /* 94c */ Vector mSurfaceVelocity;
    /* 95c */ PlaneVector mColliderOffset;
    /* 968 */ PlaneVector mUnk_968;
    /* 974 */ PlaneVector mPathVelocity;
    /* 980 */ SlotPlayerFn mCurrentFunc;
    /* 988 */ SlotPlayerFn mPrevFunc;
    /* 990 */ SlotPlayerFn mActionFunc;
    /* 998 */ SlotPlayerVoidNoArgFn mTargetSpeedFunc;
    /* 9a0 */ SlotPlayerVoidNoArgFn mAfterMoveFunc;
    /* 9a8 */ s32 mAnimationStartFrameKind;
    /* 9ac */ s32 mAnimationBlendFlag;
    /* 9b0 */ u32 mRotationAngle;
    /* 9b4 */ s32 mTexturePatternAnimationIndex;
    /* 9b8 */ u32 mGroundContactTimer;
    /* 9bc */ s32 mPipeEntranceResult;
    /* 9c0 */ s32 mSavedAnimationIndex;
    /* 9c4 */ s32 mMoverPushedSideBits;
    /* 9c8 */ u32 mTopTileValue;
    /* 9cc */ u32 mPrevTopTileValue;
    /* 9d0 */ u32 mUnk_9d0;
    /* 9d4 */ u32 mBodyEmitterHandle;
    /* 9d8 */ u32 mUnk_9d8;
    /* 9dc */ u32 mUnk_9dc;
    /* 9e0 */ u32 mCenterEmitterHandles[8];
    /* a00 */ u32 mUnk_a00;
    /* a04 */ u32 mTrackedEmitterHandles[0x16];
    /* a5c */ u32 mTriplePositiveSecondEmitterHandle;
    /* a60 */ u32 mTriplePositiveThirdEmitterHandle;
    /* a64 */ u32 mTripleNegativeFirstEmitterHandle;
    /* a68 */ u32 mTripleNegativeSecondEmitterHandle;
    /* a6c */ u32 mTripleNegativeThirdEmitterHandle;
    /* a70 */ u32 mTrackedPairFirstEmitterHandle;
    /* a74 */ u32 mTrackedPairSecondEmitterHandle;
    /* a78 */ u32 mPairPositiveFirstEmitterHandle;
    /* a7c */ u32 mPairPositiveSecondEmitterHandle;
    /* a80 */ u32 mPairNegativeFirstEmitterHandle;
    /* a84 */ u32 mPairNegativeSecondEmitterHandle;
    /* a88 */ u32 mGiantContactEmitterHandle;
    /* a8c */ u32 mPowerThreeEmitterHandle;
    /* a90 */ u32 mShootFlightEmitterHandle;
    /* a94 */ u32 mSurfaceThreePositiveEmitterHandle;
    /* a98 */ u32 mSurfaceThreeNegativeEmitterHandle;
    /* a9c */ u32 mSurfacePositiveEmitterHandle;
    /* aa0 */ u32 mSurfaceNegativeEmitterHandle;
    /* aa4 */ u32 mSinglePositiveEmitterHandle;
    /* aa8 */ u32 mSingleNegativeEmitterHandle;
    /* aac */ u32 mHangSecondEmitterHandle;
    /* ab0 */ u32 mHangFirstEmitterHandle;
    /* ab4 */ u32 mWallSecondEmitterHandle;
    /* ab8 */ u32 mWallFirstEmitterHandle;
    /* abc */ u32 mHangWallEmitterHandle;
    /* ac0 */ u32 mBigEmitterHandles[3];
    /* acc */ u32 mSmallEmitterHandles[3];
    /* ad8 */ s32 mAnimationSpeed;
    /* adc */ s32 mPowerScalePerCall;
    /* ae0 */ s32 mPowerScaleTarget;
    /* ae4 */ s32 mDrawScaleFactor;
    /* ae8 */ u8 pad_ae8[0xaec - 0xae8];
    /* aec */ s32 mCenterOffsetX;
    /* af0 */ s32 mCenterOffsetZ;
    /* af4 */ s32 mFacingReversalSpeed;
    /* af8 */ s32 mDrawScaleXZFactor;
    /* afc */ s32 mDrawScaleYFactor;
    /* b00 */ s32 mScaleYFactor;
    /* b04 */ s32 mShootDepthSum;
    /* b08 */ s32 mDrivenPosX;
    /* b0c */ s32 mModelVerticalOffset;
    /* b10 */ s32 mSurfaceSpeed;
    /* b14 */ s32 mUnk_b14;
    /* b18 */ s32 mStartCenterY;
    /* b1c */ s32 mNegatedCenterOffsetX;
    /* b20 */ s32 mNegatedCenterOffsetY;
    /* b24 */ s32 mTargetHeightOffset;
    /* b28 */ s32 mTargetRangeHalfWidth;
    /* b2c */ u8 pad_b2c[0xb3c - 0xb2c];
    /* b3c */ s32 mSavedAnimationSpeed;
    /* b40 */ u8 pad_b40[0xb48 - 0xb40];
    /* b48 */ s32 mLineAdvanceResult;
    /* b4c */ u8 pad_b4c[0xb50 - 0xb4c];
    /* b50 */ union {
        s16 mUnk_b50;
        s16 mCurrentFuncTimer;
        s16 mStartSlopeTiltAngle;
        s16 mCurrentSpinAnglePerCall;
        s16 mKnockBackVariant;
        s16 mProjectileFacing;
        s16 mThrowAnimationFrame;
        s16 mIsOnNet;
        s16 mIsNetAttackRepeat;
        s16 mIsRidingLine;
        s16 mIsPaddleStrokePending;
    };
    /* b52 */ union {
        s16 mUnk_b52;
        s16 mPreviousFacing;
        s16 mCarryThrowFacing;
        s16 mGroundPoundImpactCount;
        s16 mWallHitDelayTimer;
        s16 mIsJumpKeyLatched;
        s16 mLineEndBits;
        s16 mIsLandingHold;
    };
    /* b54 */ union {
        s16 mUnk_b54;
        s16 mContactRefreshDelayTimer;
        s16 mLineKind;
    };
    /* b56 */ union {
        s16 mDoesHoldVertically;
        s16 mSignedLineValue;
    };
    /* b58 */ s16 mIsQuarterAngleLaunch;
    /* b5a */ u8 pad_b5a[0xb60 - 0xb5a];
    /* b60 */ union {
        s16 mActionFuncTimer;
        s16 mTargetAngleY;
        s16 mPathPointIndex;
    };
    /* b62 */ s16 mUnk_b62;
    /* b64 */ u8 pad_b64[0xb68 - 0xb64];
    /* b68 */ s16 mUnk_b68;
    /* b6a */ s16 mUnk_b6a;
    /* b6c */ s16 mRepeatedDigit;
    /* b6e */ s16 mGoalPoleTimer;
    /* b70 */ s16 mWallContactFrames;
    /* b72 */ s16 mUnk_b72;
    /* b74 */ u8 pad_b74[0xb76 - 0xb74];
    /* b76 */ s16 mUnk_b76;
    /* b78 */ s16 mUnk_b78;
    /* b7a */ s16 mSlopeTiltAngle;
    /* b7c */ s16 mScaleYTimer;
    /* b7e */ s16 mContactSlopeAngle;
    /* b80 */ s16 mGateTimer;
    /* b82 */ s16 mNoGravityTimer;
    /* b84 */ s16 mDrivenAnglePerCall;
    /* b86 */ s16 mUnk_b86;
    /* b88 */ s16 mUnk_b88;
    /* b8a */ u8 pad_b8a[0xb8c - 0xb8a];
    /* b8c */ s16 mLineAttachTimer;
    /* b8e */ s16 mSpinAnglePerCall;
    /* b90 */ s16 mFlagClearTimer;
    /* b92 */ s16 mEmitterTimers[3];
    /* b98 */ s16 mAimAngle;
    /* b9a */ u16 mSavedAnimationFrame;
    /* b9c */ u8 mFacingAtUpdateStart;
    /* b9d */ s8 mModelIndex;
    /* b9e */ s8 mCurrentFuncStep;
    /* b9f */ u8 mIsContactRefreshEnabled;
    /* ba0 */ s8 mJumpStage;
    /* ba1 */ s8 mJumpKind;
    /* ba2 */ s8 mUnk_ba2;
    /* ba3 */ u8 mJumpChainTimer;
    /* ba4 */ u8 pad_ba4;
    /* ba5 */ u8 mUnk_ba5;
    /* ba6 */ s8 mPowerChangeState;
    /* ba7 */ s8 mPowerChangeTimer;
    /* ba8 */ u8 mUnk_ba8;
    /* ba9 */ s8 mPowerChangeKind;
    /* baa */ u8 mUnk_baa;
    /* bab */ u8 mUnk_bab;
    /* bac */ u8 pad_bac;
    /* bad */ s8 mActionFuncStep;
    /* bae */ u8 mUnk_bae;
    /* baf */ s8 mShellModelShown;
    /* bb0 */ u8 mUnk_bb0;
    /* bb1 */ s8 mScaleYState;
    /* bb2 */ u8 mPendingDamage;
    /* bb3 */ s8 mPendingDamageKind;
    /* bb4 */ u8 mSlopeClass;
    /* bb5 */ u8 pad_bb5;
    /* bb6 */ s8 mPaletteRow;
    /* bb7 */ u8 mRunDownTimer;
    /* bb8 */ u8 mDefaultActionDelayTimer;
    /* bb9 */ u8 mUnk_bb9;
    /* bba */ u8 mCarryKeyTimer;
    /* bbb */ u8 mWallJumpLeftTimer;
    /* bbc */ u8 mWallJumpRightTimer;
    /* bbd */ u8 mTreeClimbEndTimer;
    /* bbe */ u8 mInputLockTimer;
    /* bbf */ u8 mWallJumpRepeatTimer;
    /* bc0 */ u8 mCenterTransientTimer;
    /* bc1 */ u8 mPowerChangeSoundOverride;
    /* bc2 */ u8 mKnockBackEndTimer;
    /* bc3 */ s8 mFixedJumpFlag;
    /* bc4 */ s8 mEndCheckDelayTimer;
    /* bc5 */ u8 mLeftKeyFrames;
    /* bc6 */ u8 mRightKeyFrames;
    /* bc7 */ u8 mDefaultActionTimer;
    /* bc8 */ u8 mDownKeyFrames;
    /* bc9 */ u8 mDownPressInFallLatch;
    /* bca */ u8 mSpeedLimitTimer;
    /* bcb */ u8 mIsAiming;
};

class Collider;

void NopContactCallback(Collider *self, Collider *otherCollider);

struct BoundsRect;

extern const BoundsRect gSecondColliderBoundsPower0;

extern const BoundsRect gSecondColliderBoundsDefault;

void StartReversalByKeyOrGroundMove(SlotPlayer *slotPlayer, s32 funcArgument);

class SpinJumpStartParams;

class JumpStartParams;

extern s32 *gJumpStageEndAnimationTables[];

extern s32 gJumpKindFallAnimationTable[];

void StartFallWithJumpParams(SlotPlayer *player, JumpStartParams *params);

extern const u32 gJumpStartAnimationTable[7][2];

extern const s32 gHangAnimationSpeeds[32];

extern const s32 gWallAnimationSpeeds[32];

extern const s16 gEntranceInvulnerableTimers[22];

void EndGroupObjectsOutsideSlotRect(void);

typedef struct BurstCircle {
    /* 00 */ s32 mViewLeftOffset;
    /* 04 */ s32 mViewTopOffset;
    /* 08 */ s32 mRadius;
} BurstCircle;

extern const BurstCircle gTimerDigitBurstCircles3[3];

extern const BurstCircle gTimerDigitBurstCircles4[4];

extern const BurstCircle gTimerDigitBurstCircles5[5];

extern const BurstCircle gTimerDigitBurstCircles6[6];

extern const BurstCircle gTimerDigitBurstCircles7[7];

extern const BurstCircle gTimerDigitBurstCircles8[8];

extern const BurstCircle gTimerDigitBurstCircles9[9];

void StartDefaultActionWithGroundMove(SlotPlayer *object);

extern const s32 gPowerChangeScaleRows[7][7];

extern const s32 gPowerChangeOffsetRows[7][7];

extern StartAnimationRow gStartAnimationTable[];

Process *CreateSlotPlayer(void);
