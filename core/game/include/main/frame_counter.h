#pragma once

#include "types.h"
#include "model_draw_state.h"

class Vector;

struct CourseFileTableEntry {
    /* 00 */ u32 mTableOffset;
    /* 04 */ u32 mTableSize;
};

extern u32 gCourseTableFileIds[];

extern u32 gTableRecordSizes[];

extern "C" {
void ResetPathProgress(void);
void RefreshPathLengths(void);
void RefreshPathOffsetsAndTotal(void);
void CreatePickedProcessByCoinsAndSound(s32 slotIndex);
s32 AddGaugeValueClamped(s32 slotIndex, s32 amount);
s32 _u32_div_f(s32 a, s32 b);
void SetCoinCount(s32 slotIndex, u32 coins);
u32 GetCoinCount(s32 slotIndex);
void SetScore(s32 slotIndex, u32 score);
u32 GetScore(s32 slotIndex);
void SetSlotStoredPower(s32 slotIndex, u32 storedPower);
u32 GetSlotStoredPower(s32 slotIndex);
void SetSlotPower(s32 slotIndex, s8 value);
s32 GetSlotPower(s32 slotIndex);
}

BOOL TryLoadCourseTables(s32 flatIndex);

s32 FillSubgroupTableAndFindRemembered(s32 flatItemIndex);

u32 GetLifeRemovalCount(s32 slotIndex);

void AddLifeRemovalIfTimeRemaining(s32 slotIndex);

void SetCollectedCoinCount(u32 slotIndex, u32 value);

u32 GetCollectedCoinCount(s32 slotIndex);

void AddCollectedCoin(s32 slotIndex);

void SetStarCoinCount(u32 slotIndex, u32 value);

void AddStarCoin(s32 slotIndex);

BOOL TryAddCoin(s32 slotIndex);

void AddScore(u32 slotIndex, s32 amount);

void SetClaimedCountPositions(s32 slotIndex, s32 value);

s32 GetClaimedCountPositions(s32 slotIndex);

void SetReachedCountPositions(s32 slotIndex, s32 value);

s32 GetReachedCountPositions(s32 slotIndex);

void SetSlotCount(u32 count);

s32 GetSlotCount(void);

void SetSlotMask(u32 value);

s32 GetSlotMask(void);

void SetSlotCharacter(s32 slotIndex, u32 character);

u32 GetSlotCharacter(s32 slotIndex);

void SetDeathStarted(s32 slotIndex, u32 value);

u32 IsDeathStarted(s32 slotIndex);

void SetMatTexPlttBase(s32 index, u32 plttBase);

u32 GetMatTexPlttBase(s32 index);

void SetMatTexImageParam(s32 index, s32 imageParam);

s32 GetMatTexImageParam(s32 index);

void RefreshViewCenterAndVelocityBySlot(u32 slotIndex);

void SetInvincibleTimer(s8 slotIndex, u32 value);

s32 GetInvincibleTimer(s8 slotIndex);

void SetSlotUnreadValue(s8 index, u32 value);

void SetColorTimer(s32 slotIndex, s32 value);

s32 GetColorTimer(s8 slotIndex);

void SetGaugeValue(s32 slotIndex, s32 value);

s32 GetGaugeValue(s32 slotIndex);

void SetSlotSignal(s32 slotIndex, s32 signal);

s32 GetSlotSignal(s32 slotIndex);

void SetMoveTargetPos(s32 targetX, s32 targetY, s32 targetZ);

void SetMoveTargetPosFromVector(Vector *position);

void SetAimPos(s32 aimX, s32 aimY, s32 aimZ);

void SetAimPosFromVector(Vector *position);

BOOL IsAimRequested(void);

void SetAimRequested(s32 value);

BOOL IsSurpriseRequested(void);

void SetSurpriseRequested(s32 value);

struct AnimationResource : NNSG3dResAnmHeader {
    /* 04 */ u16 mFrameCount;
};

class FrameCounter {
public:
    BOOL DoesStepPassFrame(s32 frameValue);
    BOOL IsAtEnd();
    void ReplaceClampBits(u32 counterFlags);
    u16 GetFrameCount();
    void ResetFrameCounter(u32 frameCount, u32 counterFlags, s32 animationSpeed, u16 startFrame);
    void AdvanceFrame();

// Low 30 bits: frame count in 12-bit fixed point; top 2 bits: both clear wraps the position, else it clamps.
    /* 00 */ u32 mFrameCountAndClampBits;
    /* 04 */ s32 mFramePosition;
    /* 08 */ s32 mSpeedPerCall;
};
