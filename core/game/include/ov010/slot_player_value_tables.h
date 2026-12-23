#pragma once

#include "types.h"
#include "main/file_slot.h"
#include "ov010/slot_player.h"
#include "block_request_and_port_messages.h"
#include "game_info_block_types.h"

struct PowerRecord;

struct BoundsRect;

struct PowerBoundsSet;

extern const s16 gAngleYByFacing[2];

class RoundBanner;

struct PowerBoundsSet {
    /* 00 */ BoundsRect mRects[16];
};

struct PowerRow {
    /* 00 */ const PowerRecord *mRecord;
    /* 04 */ const PowerBoundsSet *mBoundsSet;
    /* 08 */ const BoundsRect *mBoundsRect;
    /* 0c */ s8 mModelIndex;
    /* 0d */ s8 mPaletteRow;
    /* 0e */ u8 pad_0e[2];
};

extern const BoundsRect gPowerBoundsRectRow4;

extern const BoundsRect gPowerBoundsRectRows1256;

extern const BoundsRect gPowerBoundsRectRow3;

extern const BoundsRect gPowerBoundsRectRow0;

void HideAllWinMarks(void);

struct ColliderParams;

extern u16 gMaterialAmbient;

extern u16 gMaterialDiffuse;

extern const ColliderParams gSlotPlayerColliderParams;

extern const u32 gAnimationFileIdByCharacter[];

struct ColliderParams;

extern const ColliderParams gSlotPlayerSecondColliderParams;

extern const u32 gTileSideContactFlagByFacing[];

extern const u32 gSpinJumpSoundIds[];

struct ShootLaunch {
    /* 00 */ s32 mSpeed;
    /* 04 */ s32 mUnk_04;
    /* 08 */ s16 mAngleX;
    /* 0a */ s16 mAngleY;
    /* 0c */ s16 mUnk_0c;
};

extern const s32 gTargetSpeedByFacingTable[];

extern const s32 gNotUphillInputSpeedPerCallTable[];

extern const s32 gNotUphillNoInputSpeedPerCallTable[];

extern const s32 gUphillInputSpeedPerCallTable[];

extern const s32 gUphillNoInputSpeedPerCallTable[];

extern const s32 gStarRollUndersideHalfHeightTable[];

extern const u32 gMonkeyStartSoundIds[];

extern const s32 gNetAttackBounds[4];

extern const u16 gBodyOnNetSoundFrames[2][2];

extern const u32 gCarryThrowSoundIds[][2];

extern const u32 gBuriedSoundIds[];

extern const u32 gEShockSoundIds[];

extern const u8 gKnockBackAnimationIds[];

extern const u8 gKnockBackAnimationFrameLimits[];

extern const s32 gKnockBackSpeedSigns[];

extern const u32 gJumpHangSoundIds[];

extern const u32 gWallJumpSoundIds[][3];

extern const u32 gJumpStage1SoundIds[][2];

extern const u32 gJumpStage2SoundIds[];

extern const u32 gHangUpSoundIds[];

extern const u32 gWallWalkDownSoundIds[];

extern const u32 gRopeWaitTwoSoundIds[];

extern const u32 gAnimationSoundIds[];

extern const u32 gDeathAndShootStopSoundIds[];

extern const u32 gDeathRiseSoundIds[];

extern const BurstCircle gTimerDigitBurstCircles1;

extern const BurstCircle gTimerDigitBurstCircles2[2];

#define PLAYER_ANIMATION_WAIT 0x0

#define PLAYER_ANIMATION_WALK 0x1

#define PLAYER_ANIMATION_RUN 0x2

#define PLAYER_ANIMATION_B_DASH 0x3

#define PLAYER_ANIMATION_B_DASH_TWO 0x4

#define PLAYER_ANIMATION_JUMP 0x5

#define PLAYER_ANIMATION_JUMP_TWO 0x6

#define PLAYER_ANIMATION_JUMPED 0x7

#define PLAYER_ANIMATION_TWO_JUMPED 0xa

#define PLAYER_ANIMATION_TURN 0xc

#define PLAYER_ANIMATION_TRNED 0xd

#define PLAYER_ANIMATION_HIPSR 0xe

#define PLAYER_ANIMATION_HIPAT 0xf

#define PLAYER_ANIMATION_HIPED 0x10

#define PLAYER_ANIMATION_STOOP 0x11

#define PLAYER_ANIMATION_FIRE_AT 0x12

#define PLAYER_ANIMATION_SLIP 0x14

#define PLAYER_ANIMATION_SLIPED 0x15

#define PLAYER_ANIMATION_SLPBK 0x18

#define PLAYER_ANIMATION_LOST 0x19

#define PLAYER_ANIMATION_CARRY_START 0x1c

#define PLAYER_ANIMATION_CARRY_WAIT 0x1d

#define PLAYER_ANIMATION_CARRY_WALK 0x1e

#define PLAYER_ANIMATION_CARRY_THROW 0x1f

#define PLAYER_ANIMATION_SCALE_UP 0x20

#define PLAYER_ANIMATION_WJMP 0x21

#define PLAYER_ANIMATION_WSLD 0x22

#define PLAYER_ANIMATION_SWIM_WAIT 0x24

#define PLAYER_ANIMATION_PADDLE_ONE 0x25

#define PLAYER_ANIMATION_SWIM 0x26

#define PLAYER_ANIMATION_PADDLE_TWO 0x27

#define PLAYER_ANIMATION_TREE_START 0x29

#define PLAYER_ANIMATION_TREE_WAIT 0x2a

#define PLAYER_ANIMATION_TREE_CLIMB 0x2b

#define PLAYER_ANIMATION_TREE_POSE 0x2c

#define PLAYER_ANIMATION_PUSH 0x2e

#define PLAYER_ANIMATION_SPIN_JUMP 0x2f

#define PLAYER_ANIMATION_SPIN_JUMP_END 0x30

#define PLAYER_ANIMATION_MONKEY_START 0x31

#define PLAYER_ANIMATION_MONKEY_WAIT_R 0x32

#define PLAYER_ANIMATION_MONKEY_WAIT_L 0x33

#define PLAYER_ANIMATION_MONKEY_R_TO_L 0x34

#define PLAYER_ANIMATION_MONKEY_L_TO_R 0x35

#define PLAYER_ANIMATION_FIREJMP 0x36

#define PLAYER_ANIMATION_SQUAT_START 0x37

#define PLAYER_ANIMATION_PADDLE_CARRY 0x39

#define PLAYER_ANIMATION_SWIM_THROW 0x3a

#define PLAYER_ANIMATION_SHOOT 0x3d

#define PLAYER_ANIMATION_E_SHOCK 0x3e

#define PLAYER_ANIMATION_ROPE_WALK 0x40

#define PLAYER_ANIMATION_BIG_WALK 0x41

#define PLAYER_ANIMATION_BIG_JUMP_ST 0x42

#define PLAYER_ANIMATION_BIG_JUMP_ED 0x43

#define PLAYER_ANIMATION_BIG_HIP_ST 0x44

#define PLAYER_ANIMATION_BIG_HIP_AT 0x45

#define PLAYER_ANIMATION_BIG_HIP_ED 0x46

#define PLAYER_ANIMATION_WALL_WAIT 0x47

#define PLAYER_ANIMATION_WALL_WALK_L 0x48

#define PLAYER_ANIMATION_WALL_WALK_R 0x49

#define PLAYER_ANIMATION_HANG_START 0x4a

#define PLAYER_ANIMATION_HANG_UP 0x4b

#define PLAYER_ANIMATION_HANG_WAIT 0x4c

#define PLAYER_ANIMATION_HANG_WALK_L 0x4d

#define PLAYER_ANIMATION_HANG_WALK_R 0x4e

#define PLAYER_ANIMATION_ROPE_SWING 0x4f

#define PLAYER_ANIMATION_SPIN_JUMP_TWO 0x50

#define PLAYER_ANIMATION_TWO_JMP_C_TWO 0x57

#define PLAYER_ANIMATION_LOW_WALK 0x5d

#define PLAYER_ANIMATION_DEAD 0x5e

#define PLAYER_ANIMATION_DEAD_POSE 0x5f

#define PLAYER_ANIMATION_GOAL_JUMP 0x60

#define PLAYER_ANIMATION_GOAL_PUTON_CAP 0x61

#define PLAYER_ANIMATION_DOOR_WALK 0x62

#define PLAYER_ANIMATION_BIG_JMP_TWO 0x65

#define PLAYER_ANIMATION_ROPE_WAIT 0x66

#define PLAYER_ANIMATION_ROPE_JUMP_ED 0x67

#define PLAYER_ANIMATION_ZERO_G_WALK 0x68

#define PLAYER_ANIMATION_ZERO_G_JUMP 0x69

#define PLAYER_ANIMATION_ZERO_G_JUMP_TWO 0x6a

#define PLAYER_ANIMATION_ZERO_G_JUMP_ED 0x6b

#define PLAYER_ANIMATION_SPIN_JUMP_ST 0x6d

#define PLAYER_ANIMATION_SHELL_IN 0x6e

#define PLAYER_ANIMATION_STAR_ROLL 0x6f

#define PLAYER_ANIMATION_NET_WAIT 0x71

#define PLAYER_ANIMATION_E_DAMAGE_TWO 0x73

#define PLAYER_ANIMATION_NET_ATTACK 0x74

#define PLAYER_ANIMATION_JUMP_HANG 0x79

#define PLAYER_ANIMATION_SWIM_WALK 0x7a

#define PLAYER_ANIMATION_SWIM_STANDING 0x7b

#define PLAYER_ANIMATION_BURIED 0x7c

#define PLAYER_ANIMATION_BURIED_ED 0x7d

#define PLAYER_ANIMATION_BURIED_ST 0x7e

#define PLAYER_ANIMATION_BURIED_DAMAGE 0x7f

#define PLAYER_ANIMATION_BIG_HIP_SQUAT 0x80

#define PLAYER_ANIMATION_SWIM_DEAD 0x81

#define PLAYER_ANIMATION_ROPE_WAIT_TWO 0x82

#define PLAYER_ANIMATION_BIG_WAIT 0x83

#define PLAYER_ANIMATION_FIND 0x84

#define PLAYER_ANIMATION_FIND_LOOP 0x85

#define PLAYER_ANIMATION_FIND_SURPRISE 0x86

#define PLAYER_ANIMATION_BOSS_KEY_GET 0x87

#define PLAYER_ANIMATION_BIG_GOAL 0x88

#define PLAYER_ANIMATION_M_KISS 0x89

#define PLAYER_ANIMATION_M_FALL_WAIT 0x8a

#define PLAYER_ANIMATION_M_ESCORT 0x8b

#define PLAYER_ANIMATION_M_SHY 0x8c

#define PLAYER_ANIMATION_GOAL_JUMP_ED 0x8d

#define PLAYER_ANIMATION_BT_WAIT 0x8e

#define PLAYER_ANIMATION_BT_SURPRISE 0x8f

#define PLAYER_ANIMATION_PEA_PLANT 0x90

#define PLAYER_ANIMATION_PEA_PLANT_ST 0x91

#define PLAYER_ANIMATION_PEA_PLANT_WAIT 0x92

#define PLAYER_ANIMATION_JR_CREAR 0x93

struct StartAnimationRow {
    /* 00 */ u32 mFileId;
    /* 04 */ u32 mEntryIndex;
    /* 08 */ u32 mClampBits;
    /* 0c */ s32 mBlendFrameCount;
    /* 10 */ s32 mTexturePatternIndex;
};

struct SecondAnimationRow {
    /* 00 */ u32 mFileId;
    /* 04 */ u32 mEntryIndex;
    /* 08 */ u32 mClampBits;
};

extern const u32 gGiantPowerSoundIdByCharacter[];

extern const SecondAnimationRow gSecondAnimationTable[];

extern const u32 gWaitAnimationFileEntries[2][2];

extern const u32 gWalkAnimationFileEntries[2][2];

extern const u32 gRunAnimationFileEntries[2][2];

extern const u32 gJumpedAnimationFileEntries[2][2];
