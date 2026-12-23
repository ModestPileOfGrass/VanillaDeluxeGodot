#include "coop.h"  // PORT: coop
#include "main/remembered_game_state.h"
#include "main/slot_input.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/halt_screen_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_3/thread_and_vram_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/course_table.h"
#include "autoload_2/vector.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/screen_transition.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "vram_load_2d_graphics.h"
#include "formatted_text_to_buffer.h"
#include "vram_load_3d_graphics.h"
#include "card_removal_handling.h"

static inline BOOL IsLinkSession(void) {
    return gLinkSessionKind != 0;
}

extern "C" int hw_level_override[5];

void SetupCourseAndRequestObject(u32 objectId, s32 linkSessionKind, u8 groupIndex, u8 subgroupIndex, u8 itemIndex,
                                 u8 slotIndex, u8 slotMask, u8 firstSlotCharacter, u8 secondSlotCharacter, u8 slotPower,
                                 u8 subitemIndex, u8 setupBits, u32 unusedValue, u32 unusedParam14,
                                 u32 unusedSecondValue, u32 unusedParam16, u32 randomSeed) {
    ObjectArgument argumentFields;
    u16 flatItemIndex;
    u8 slotCount;
    u32 objectArgument;
    // PORT: tests can start any level: core/platform/sys_state.cpp
    if (hw_level_override[0] >= 0) {
        groupIndex = hw_level_override[0];
        subgroupIndex = hw_level_override[1];
        itemIndex = hw_level_override[2];
        if (hw_level_override[3] >= 0) {
            slotPower = hw_level_override[3];
        }
        if (hw_level_override[4] >= 0) {
            subitemIndex = hw_level_override[4];
        }
    }
    if (linkSessionKind == 0) coop_level_start(&slotMask, &firstSlotCharacter, &secondSlotCharacter);  // PORT: coop
    gInputBufferMode = 0;
    gCurrentGroup = groupIndex;
    gCurrentSubgroup = subgroupIndex;
    gUnreadItemIndex = itemIndex;
    flatItemIndex = ComputeFlatItemIndex(groupIndex, subgroupIndex, itemIndex);
    slotCount = 0;
    if (slotMask & 1) {
        slotCount++;
    }
    if (slotMask & 2) {
        slotCount++;
    }
    SetSlotCount(slotCount);
    SetSlotMask(slotMask);
    SetSlotCharacter(0, firstSlotCharacter);
    SetSlotCharacter(1, secondSlotCharacter);
    SetSlotPower(0, slotPower);
    if (!coop_campaign()) SetSlotPower(1, slotPower);  // PORT: coop, the second player keeps his own
    *((u32 *) (&argumentFields)) = 0;
    argumentFields.mFlatItemIndex = flatItemIndex;
    argumentFields.mEntryId = subitemIndex;
    objectArgument = *((u32 *) (&argumentFields));
    if (setupBits & 1) {
        gCourseSetupFlags &= ~1;
    } else {
        gCourseSetupFlags |= 1;
    }
    if (setupBits & 2) {
        gCourseSetupFlags |= 2;
    } else {
        gCourseSetupFlags &= ~2;
    }
    SetActionMasksByButtonLayout(gButtonLayouts[0], 0);
    SetActionMasksByButtonLayout(gButtonLayouts[1], 1);
    if (IsLinkSession()) {
        gCourseSetupFlags &= ~0x10;
    } else {
        gCourseSetupFlags |= 0x10;
    }
    if (coop_campaign()) {  // PORT: coop, the level goes on while one player changes or enters a pipe
        gCourseSetupFlags &= ~0x10;
        slotIndex = coop_own;
    }
    gCurrentSlot = slotIndex;
    gObjectRequestBits = 1;
    gLinkSessionKind = linkSessionKind;
    RequestObjectAndFadeOut(objectId, objectArgument);
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    gRandomSeed = randomSeed;
    ResetFlagsSlotsAndRandom();
    GX_LoadBGPltt(gBgPlttLoadSource, 0, 2);
}

u32 AdvanceRandomAndCount(void) {
    u32 randomValue;

    randomValue = AdvanceRandomState(&gCountedRandomState.mStateWord);
    gCountedRandomAdvanceCount += 1;
    return randomValue;
}

void ClearUnreadByteArray(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        gUnreadBytes[i] = 0;
    }
}

void SetRevealPathRowFromFlagWord(u32 flagWord) {
    gRevealSetIndices[0] = (flagWord >> 28) & 1;
    gRevealSetIndices[1] = 0;
    gRevealSetIndices[2] = 0;
    gRevealSetIndices[3] = 0;
}

s32 AddBitPendingOrRememberedAndCount(u32 coinIndex) {
    u8 bitMask;
    s32 setBitCount;
    s32 i;
    u8 currentMask;

    bitMask = 1 << coinIndex;
    if (gPendingCourseLowBits & bitMask) {
        gRememberedLowBits |= bitMask;
    } else {
        gPendingCourseLowBits |= bitMask;
    }
    gUnreadCoinBits |= bitMask;
    currentMask = gPendingCourseLowBits;
    setBitCount = 0;
    for (i = 0; i < 3; i++) {
        if (currentMask & (1 << i)) {
            setBitCount++;
        }
    }
    return setBitCount;
}

void NopWrapPositionFunc(void) {}

void WrapPositionX(Vector *position) {
    position->x &= gWrapMask;
}

void WrapPositionXAddPeriodBelowLimit(Vector *position, BOOL applyLimit) {
    position->x &= gWrapMask;
    if (applyLimit) {
        if (position->x < gWrapLimit) {
            position->x += gWrapMask + 1;
        }
    }
}

void SetWrapPositionFunc(u32 wrapLevel) {
    gWrapPositionFunc = gWrapPositionFuncs[wrapLevel];
}

BOOL IsRememberedCourseCurrent(void) {
    if (gRememberedCourseIndex != (u8) gSaveCache.mCourseIndex) {
        return FALSE;
    }
    return gRememberedWorldIndex == (u8) gSaveCache.mWorldIndex;
}

void SetRememberedCourseAndLowBits(void) {
    u8 bitsSnapshot;

    bitsSnapshot = gPendingCourseLowBits;
    gRememberedCourseIndex = gSaveCache.mCourseIndex;
    gRememberedWorldIndex = gSaveCache.mWorldIndex;
    gRememberedLowBits = bitsSnapshot;
}

void ResetRememberedGameState(void) {
    gRememberedCourseIndex = 0xff;
    gRememberedWorldIndex = 0xff;
    gRememberedProgress = 0;
    gIsRememberedGameStateSet = 0;
}

void SetCurrentCourseFirstEntryFlags(void) {
    u8 entryFlags;
    s32 worldIndex;

    entryFlags = 0x80;
    worldIndex = gSaveCache.mWorldIndex;
    if (worldIndex == 7) {
        if (gSaveCache.mCourseIndex == 12) {
            entryFlags |= 0x10;
        }
    }
    gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][(u8) gSaveCache.mCourseIndex] |= entryFlags;
    gSceneStateFlags |= 4;
}

void SetIrqsPerFrame(s32 irqsPerFrame) {
    gIrqsPerFrame = irqsPerFrame;
    gSleepIrqsPerFrame = irqsPerFrame;
}

void CopyGameStateToSaved(void) {
    s32 i;
    u8 *unusedPtr;

    gSavedGameState.mLivesRemaining = GetSlotLivesRemaining(0);
    gSavedGameState.mCoinCount = GetCoinCount(0);
    gSavedGameState.mScore = GetScore(0);
    gSavedGameState.mSlotPower = GetSlotPower(0);
    gSavedGameState.mSlotStoredPower = GetSlotStoredPower(0);
    gSavedGameState.mRunningScore = gSaveCache.mRunningScore;
    for (i = 0; i < 2; i++) {
        gSavedGameState.mRoamingCourseIndices[i] = gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][i][0];
        gSavedGameState.mRoamingKindIndices[i] = gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][i][1];
    }
    gSavedGameState.mCourseIndex = gRememberedCourseIndex;
    gSavedGameState.mWorldIndex = gRememberedWorldIndex;
    gSavedGameState.mIsRememberedGameStateSet = gIsRememberedGameStateSet;
    gSavedGameState.mProgress = gRememberedProgress;
}

void RestoreSavedGameState(void) {
    s32 i;
    s32 j;

    SetLivesRemaining(0, gSavedGameState.mLivesRemaining);
    SetCoinCount(0, gSavedGameState.mCoinCount);
    SetScore(0, gSavedGameState.mScore);
    SetSlotPower(0, gSavedGameState.mSlotPower);
    SetSlotStoredPower(0, gSavedGameState.mSlotStoredPower);
    gSaveCache.mRunningScore = gSavedGameState.mRunningScore;
    j = gSaveCache.mWorldIndex;
    for (i = 0; i < 2; i++) {
        gSaveCache.mRoamingEntries.mEntries[j][i][0] = gSavedGameState.mRoamingCourseIndices[i];
        gSaveCache.mRoamingEntries.mEntries[j][i][1] = gSavedGameState.mRoamingKindIndices[i];
    }
    gRememberedCourseIndex = gSavedGameState.mCourseIndex;
    gRememberedWorldIndex = gSavedGameState.mWorldIndex;
    gIsRememberedGameStateSet = gSavedGameState.mIsRememberedGameStateSet;
    gRememberedProgress = gSavedGameState.mProgress;
}

void SetCaptureOutputLevel(u32 captureOutputLevel) {
    gSaveCache.mSlotIndexBlock.mCaptureOutputLevel = captureOutputLevel;
    switch (captureOutputLevel) {
        case 0:
            SetCaptureOutputEffectUnguarded(1);
            break;
        case 1:
            SetCaptureOutputEffectUnguarded(2);
            break;
        case 2:
        default:
            SetCaptureOutputEffectUnguarded(0);
            break;
    }
}
