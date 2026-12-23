#pragma once

#include "types.h"
#include "main/save_blocks.h"
#include "thread_scheduler_2.h"

class ScreenTransitionHolder;

class Vector;

// SavedGameState: filled by CopyGameStateToSaved, written back by RestoreSavedGameState.
typedef struct SavedGameState {
    /* 0x00 */ u32 mLivesRemaining;
    /* 0x04 */ u32 mCoinCount;
    /* 0x08 */ u32 mScore;
    /* 0x0c */ u32 mRunningScore;
    /* 0x10 */ u32 mProgress;
    /* 0x14 */ s8 mSlotPower;
    /* 0x15 */ u8 mSlotStoredPower;
    /* 0x16 */ u8 mCourseIndex;
    /* 0x17 */ u8 mWorldIndex;
    /* 0x18 */ u8 mIsRememberedGameStateSet;
    /* 0x19 */ u8 mRoamingCourseIndices[2];
    /* 0x1b */ u8 mRoamingKindIndices[2];
} SavedGameState;

typedef struct ObjectArgument {
    /* 0x00 */ u8 mUnk_00;
    /* 0x01 */ u8 mEntryId;
    /* 0x02 */ u16 mFlatItemIndex;
} ObjectArgument;

// ObjectArgumentWord: a u32 object argument, read as ObjectArgument fields.
typedef union ObjectArgumentWord {
    u32 mWord;
    ObjectArgument mFields;
} ObjectArgumentWord;

extern ScreenTransitionHolder gScreenTransitionHolder;
extern s32 gLoopProcNumber;
extern void (*gWrapPositionFunc)(void *position, s32 applyLimit);
extern void (*gWrapPositionFuncs[3])(void *position, s32 applyLimit);
extern u8 gCurrentSubgroup;
extern s32 gCurrentSlot;

#ifdef __cplusplus
extern "C" {
#endif
void SetCaptureOutputLevel(u32 captureOutputLevel);
void SetIrqsPerFrame(s32 irqsPerFrame);
u32 AdvanceRandomAndCount(void);
void SetCoinCount(s32 slotIndex, u32 coins);
void SetScore(s32 slotIndex, u32 score);
void SetSlotPower(s32 slotIndex, s8 value);
void SetSlotStoredPower(s32 slotIndex, u32 storedPower);
u32 GetCoinCount(s32 slotIndex);
u32 GetScore(s32 slotIndex);
s32 GetSlotPower(s32 slotIndex);
u32 GetSlotStoredPower(s32 slotIndex);
#ifdef __cplusplus
}
#endif

void SetSlotCount(u32 count);
void SetSlotMask(u32 value);
void SetSlotCharacter(s32 slotIndex, u32 character);

void RestoreSavedGameState(void);
void CopyGameStateToSaved(void);
void SetCurrentCourseFirstEntryFlags(void);
void ResetRememberedGameState(void);
void SetRememberedCourseAndLowBits(void);
BOOL IsRememberedCourseCurrent(void);
void SetWrapPositionFunc(u32 wrapLevel);
void WrapPositionXAddPeriodBelowLimit(Vector *position, BOOL applyLimit);
void WrapPositionX(Vector *position);
void NopWrapPositionFunc(void);
s32 AddBitPendingOrRememberedAndCount(u32 coinIndex);
void SetRevealPathRowFromFlagWord(u32 flagWord);
void ClearUnreadByteArray(void);
void SetupCourseAndRequestObject(u32 objectId, s32 linkSessionKind, u8 groupIndex, u8 subgroupIndex, u8 itemIndex,
                                 u8 slotIndex, u8 slotMask, u8 firstSlotCharacter, u8 secondSlotCharacter, u8 slotPower,
                                 u8 subitemIndex, u8 setupBits, u32 unusedValue, u32 unusedParam14,
                                 u32 unusedSecondValue, u32 unusedParam16, u32 randomSeed);
