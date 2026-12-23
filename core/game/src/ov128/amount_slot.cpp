#include "ov128/amount_slot.h"
#include "types.h"
#include "fixed12.h"
#include "ov128/common.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/touch_record.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "ov128/oam_source_entries.h"
#include "main/common.h"
#include "timing.h"
#include "ov127/amount_slot_used_slots_entries.h"

s16 gStatus;
s32 gSlotCountLimit = 5;
s32 gSignedNumberEnabled = 1;
s32 gAddDisabled;
s32 gLastRemoveBackIndex;
s32 gUsedSlotCount;
s32 gAmountRemaining;
s32 gSlotsRemaining;
s32 gLastAddAllIndex;
s32 gTimer;
s32 gSoundPending;
s32 gSlotIndex;
s32 gSignedNumber;
s32 gSignedNumberVisible;
s32 gPacedCount;
void (*gHandlerFunc)(void);
s32 gLastRemoveOneMoreIndex;
s32 gLastRemoveFrontIndex;
AmountSlot gSlots[20];

inline AmountSlot::AmountSlot() {}

void ResetSlots(void) {
    for (s32 slotIndex = 0; slotIndex < 20; slotIndex++) {
        gSlots[slotIndex].ResetSlot();
    }
    gSlotIndex = 0;
    gUsedSlotCount = 0;
    gSlotCountLimit = 5;
    gSlotsRemaining = 0;
    gAmountRemaining = 0;
    gTimer = 0;
    gStatus = 0;
    gAddDisabled = 0;
    gAddInProgress = 0;
    gSoundPending = 0;
    gSignedNumber = 0;
    gSignedNumberVisible = 0;
    gSignedNumberEnabled = 0;
    gHandlerFunc = NULL;
}

void AdvanceSlotsAndHandlerFunc(void) {
    if (gAddDisabled == 0 && gUsedSlotCount != 0) {
        u8 touchIndex = gTouchRecordIndex;
        BOOL isNewTouch = FALSE;
        if (gTouchRecords[touchIndex].mDown != 0) {
            isNewTouch = gTouchRecords[touchIndex].mDownChanged != 0;
        }
        if (isNewTouch != 0) {
            s32 touchX = gTouchRecords[touchIndex].mX;
            s32 touchY = gTouchRecords[touchIndex].mY;
            if (touchX < 64 && touchY < 80) {
                AddSlotOnTouch();
            }
        }
    }
    for (s32 slotIndex = 0; slotIndex < 20; slotIndex++) {
        gSlots[slotIndex].AdvanceHandlerFunc();
    }
    if (gHandlerFunc != NULL) {
        gHandlerFunc();
    }
}

void DrawSignedNumber(s32 value) {
    s32 magnitude = value < 0 ? -value : value;
    OamSourceEntry *signEntry;
    s32 glyphBase;
    if (value >= 0) {
        glyphBase = 20;
        signEntry = gOamSourceEntries[10];
    } else {
        signEntry = gOamSourceEntries[11];
        glyphBase = 40;
    }
    DrawFixedEntryOnScreen(110, 96, 0, -1);
    DrawMatrixEntryOnLowerAsIs(signEntry, 128, 96, NULL);
    DrawNumberUncapped(146, 96, magnitude, 0, -1, 2, glyphBase);
}

void DrawSlotsAndSignedNumber(void) {
    if (gAddDisabled == 0 && gUsedSlotCount != 0) {
        if ((gElapsedFrames & 16) != 0) {
            DrawEntriesOnLower(gUsedSlotsEntries[0], 20, 48, -1, -1);
        } else {
            DrawEntriesOnLower(gUsedSlotsEntries[1], 20, 48, -1, -1);
        }
        DrawEntriesOnLower(gUsedSlotsEntries[2], 20, 48, -1, -1);
    }
    if (gSignedNumberVisible != 0) {
        DrawSignedNumber(gSignedNumber);
    }
    for (s32 slotIndex = 0; slotIndex < 20; slotIndex++) {
        gSlots[slotIndex].DrawIfPresent();
    }
}

void StartAddSlotsLimitedByAmount(s32 count) {
    if (gAddDisabled != 0) {
        return;
    }
    ValueTableScene *liveObject = gLiveObject;
    s32 addedCount = liveObject != NULL ? liveObject->mTargetAmount : 0;
    if (count <= addedCount) {
        addedCount = count;
    }
    gUsedSlotCount = gUsedSlotCount + addedCount;
    gHandlerFunc = AdvanceMoveSlotsToRow;
    StartSound2(NCS_SE_MGM_COIN_AUTOBET);
    gAddDisabled = 1;
}

void StartAddSlotsPaced(s32 addCount) {
    gSlotCountLimit = 5;
    ApproachTargetValue(&gUsedSlotCount, 5, addCount);
    gSlotIndex = 0;
    gPacedCount = addCount;
    gAddInProgress = 1;
    gTimer = 0;
    gHandlerFunc = AdvanceMoveSlotsToRowByPacedCount;
}

void AddSlotOnTouch(void) {
    ValueTableScene *liveObject = gLiveObject;
    if ((liveObject != NULL ? liveObject->mTargetAmount : 0) == 0) {
        StartSound(NCS_SE_SYS_BUZZER);
        return;
    }
    if (gAddDisabled != 0 || gUsedSlotCount >= gSlotCountLimit) {
        StartSound(NCS_SE_SYS_BUZZER);
        return;
    }
    if (gAddInProgress != 0) {
        return;
    }
    gAddInProgress = 1;
    ApproachTargetValue(&gUsedSlotCount, gSlotCountLimit, 1);
    gSlotIndex = gUsedSlotCount - 1;
    StartSound2(NCS_SE_MGM_COIN_BET);
    gHandlerFunc = AdvanceMoveSlotsToRowByPacedCount;
}

void AdvanceMoveSlotsToRow(void) {
    if (gUsedSlotCount <= gSlotIndex) {
        return;
    }
    if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
        return;
    }
    PlaneVector targetPos((((gSlotIndex << 4) + 8) << 12), (-GetScreenGap() - 16) << 12);
    gSlots[gSlotIndex].StartMoveFromCornerRemoveAmount(&targetPos);
    StartSound2(NCS_SE_MGM_COIN_AUTOBET);
    if (gSlotIndex == gUsedSlotCount - 1) {
        gStatus = 1;
        gHandlerFunc = NULL;
    } else {
        gSlotIndex = gSlotIndex + 1;
        gTimer = 24;
    }
}

void AdvanceMoveSlotsToRowByPacedCount(void) {
    s32 slotIndex = gSlotIndex;
    if (gUsedSlotCount <= slotIndex) {
        return;
    }
    if (slotIndex < gPacedCount) {
        if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
            return;
        }
        PlaneVector targetPos((((gSlotIndex << 4) + 8) << 12), (-GetScreenGap() - 16) << 12);
        gSlots[gSlotIndex].StartMoveFromCornerRemoveAmount(&targetPos);
        StartSound2(NCS_SE_MGM_COIN_AUTOBET);
        gTimer = 24;
        if (gSlotIndex != gUsedSlotCount - 1) {
            gSlotIndex = gSlotIndex + 1;
        } else {
            gAddInProgress = 0;
            gStatus = 1;
            gHandlerFunc = NULL;
        }
    } else {
        PlaneVector targetPos((((gSlotIndex << 4) + 8) << 12), (-GetScreenGap() - 16) << 12);
        gSlots[gSlotIndex].StartMoveFromCornerRemoveAmount(&targetPos);
        gAddInProgress = 0;
        if (gSlotIndex == gUsedSlotCount - 1) {
            gStatus = 1;
            gHandlerFunc = NULL;
        } else {
            gSlotIndex = gSlotIndex + 1;
        }
    }
}

void StartRemoveAllFromBack(void) {
    gStatus = 2;
    gTimer = 0;
    gSlotsRemaining = gUsedSlotCount;
    if (gSignedNumberEnabled != 0) {
        gSignedNumber = -gUsedSlotCount;
        gSignedNumberVisible = 1;
    }
    gSoundPending = 1;
    gHandlerFunc = AdvanceRemoveFromBack;
}

void StartRemoveFromFront(s32 removeCount) {
    gStatus = 2;
    gTimer = 0;
    gSlotsRemaining = removeCount;
    if (gSignedNumberEnabled != 0) {
        gSignedNumber = -removeCount;
        gSignedNumberVisible = 1;
    }
    gSoundPending = 1;
    gHandlerFunc = AdvanceRemoveFromFront;
}

void StartRemoveOneMoreFromBack(void) {
    gStatus = 2;
    gTimer = 0;
    gSlotsRemaining = gSlotsRemaining + 1;
    gSoundPending = 1;
    gHandlerFunc = AdvanceRemoveOneMoreFromBack;
}

void StartAddAllToAmount(void) {
    gStatus = 4;
    gTimer = 30;
    gSlotsRemaining = gUsedSlotCount;
    gHandlerFunc = AdvanceAddAllToAmount;
}

void AdvanceRemoveFromBack(void) {
    if (gSlotsRemaining > 0) {
        if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
            return;
        }
        gSlots[gSlotIndex].StartRemoval();
        if (gSoundPending != 0) {
            if ((gLiveObject != NULL ? gLiveObject->mTargetAmount : 0) != 0) {
                StartSound2(NCS_SE_MGM_COIN_HYUN);
            } else {
                StartSound2(NCS_SE_MGM_COIN_HYUN2);
            }
            gSoundPending = 0;
        }
        gLastRemoveBackIndex = gSlotIndex;
        ApproachTargetValue(&gSlotIndex, 0, 1);
        if (ApproachTargetValue(&gSlotsRemaining, 0, 1) == 0) {
            gTimer = 16;
        }
        return;
    }
    if (gSlots[gLastRemoveBackIndex].mPresent != 0) {
        return;
    }
    gTimer = 60;
    gHandlerFunc = AdvanceAmountTimerThenFinish;
}

void AdvanceRemoveOneMoreFromBack(void) {
    if (gSlotsRemaining > 0) {
        if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
            return;
        }
        gSlots[gSlotIndex].StartRemoval();
        if (gSoundPending != 0) {
            if ((gLiveObject != NULL ? gLiveObject->mTargetAmount : 0) == 0 && gSlotIndex == 0) {
                StartSound2(NCS_SE_MGM_COIN_HYUN2);
            } else {
                StartSound2(NCS_SE_MGM_COIN_HYUN);
            }
            gSoundPending = 0;
        }
        gLastRemoveOneMoreIndex = gSlotIndex;
        ApproachTargetValue(&gSlotIndex, 0, 1);
        if (ApproachTargetValue(&gSlotsRemaining, 0, 1) == 0) {
            gTimer = 16;
        }
        return;
    }
    if (gSlots[gLastRemoveOneMoreIndex].mPresent != 0) {
        return;
    }
    gTimer = 60;
    gHandlerFunc = AdvanceAmountTimerThenFinish;
}

void AdvanceAmountTimerThenFinish(void) {
    if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
        return;
    }
    gStatus = 1;
    gHandlerFunc = NULL;
}

void AdvanceRemoveFromFront(void) {
    if (gSlotsRemaining > 0 && (gLiveObject != NULL ? gLiveObject->mTargetAmount : 0) != 0) {
        if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
            return;
        }
        if (gSoundPending != 0) {
            if ((gLiveObject != NULL ? gLiveObject->mTargetAmount : 0) <= gSlotsRemaining) {
                StartSound2(NCS_SE_MGM_COIN_HYUN2);
            } else {
                StartSound2(NCS_SE_MGM_COIN_HYUN);
            }
            gSoundPending = 0;
        }
        gSlots[gSlotIndex].StartRemovalFromCorner();
        gLastRemoveFrontIndex = gSlotIndex;
        if (ApproachTargetValue(&gSlotIndex, 20, 1) != 0) {
            gSlotIndex = 0;
        }
        if (ApproachTargetValue(&gSlotsRemaining, 0, 1) == 0) {
            gTimer = 16;
        }
        return;
    }
    if (gSlots[gLastRemoveFrontIndex].mPresent != 0) {
        return;
    }
    gTimer = 60;
    gHandlerFunc = AdvanceAmountTimerThenFinish2;
}

void AdvanceAmountTimerThenFinish2(void) {
    if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
        return;
    }
    gStatus = 1;
    gHandlerFunc = NULL;
}

void AdvanceAddAllToAmount(void) {
    if (gSlotsRemaining > 0) {
        if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
            return;
        }
        gSlots[gSlotIndex].StartAddToAmount();
        gLastAddAllIndex = gSlotIndex;
        ApproachTargetValue(&gSlotIndex, 0, 1);
        if (ApproachTargetValue(&gSlotsRemaining, 0, 1) == 0) {
            gTimer = 12;
        }
        return;
    }
    if (gSlots[gLastAddAllIndex].mPresent != 0) {
        return;
    }
    gStatus = 1;
    gHandlerFunc = NULL;
}

void StartAddGridToAmount(s32 amount) {
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < 20; slotIndex++) {
        gSlots[slotIndex].ClearPresent();
    }
    gAmountRemaining = amount;
    gTimer = 0;
    gStatus = 3;
    if (gSignedNumberEnabled != 0) {
        gSignedNumber = amount;
        gSignedNumberVisible = 1;
    }
    gHandlerFunc = AdvanceMoveGridToCorner;
}

void AdvanceMoveGridToCorner(void) {
    if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
        return;
    }
    s32 j = *((s32 *) (&gAmountRemaining));
    s32 delayStep = 8;
    s32 shownCount = (j > 20) ? (20) : (j);
    if (j > 20) {
        delayStep >>= 1;
    }
    s32 index;
    index = 0;
    j = index;
    if (index < shownCount) {
        j = index;
        do {
            s32 columnOffset = index % 5 << 16;
            s32 rowOffset = -(index / 5 << 16);
            PlaneVector startPoint(393216, -GetScreenGap() - 16 << 12);
            if (gAmountRemaining < 5) {
                startPoint.mX = 128 - (gAmountRemaining - 1 << 3) << 12;
            }
            startPoint.mX += columnOffset;
            startPoint.mY += rowOffset;
            gSlots[index].StartMoveToCorner(&startPoint);
            gSlots[index].mTimer += j;
            index++;
            j += delayStep;
        } while (index < shownCount);
    }
    gTimer = 0;
    gHandlerFunc = AdvanceMoveNextGridToCorner;
}

void AdvanceMoveNextGridToCorner(void) {
    s32 i;
    for (i = 0; i < 20; i++) {
        if (gSlots[i].mPresent != 0) {
            return;
        }
    }

    s32 amountRemaining = gAmountRemaining;
    if (amountRemaining > 0) {
        s32 moveCount = (amountRemaining > 20) ? (20) : (amountRemaining);
        s32 delayStep = 8;
        if (amountRemaining > 20) {
            delayStep >>= 1;
        }
        s32 index;
        index = 0;
        i = index;
        if (index < moveCount) {
            i = index;
            do {
                s32 columnOffset = index % 5 << 16;
                s32 rowOffset = -(index / 5 << 16);
                PlaneVector startPos(393216, -GetScreenGap() - 16 << 12);
                if (gAmountRemaining < 5) {
                    startPos.mX = 128 - (gAmountRemaining - 1 << 3) << 12;
                }
                startPos.mX += columnOffset;
                startPos.mY += rowOffset;
                gSlots[index].StartMoveToCorner(&startPos);
                gSlots[index].mTimer = i;
                index++;
                i += delayStep;
            } while (index < moveCount);
        }
        gTimer = 0;
    } else {
        gTimer = 60;
        gHandlerFunc = AdvanceSetLatestValueAndFinish;
    }
}

void AdvanceSetLatestValueAndFinish(void) {
    if (ApproachTargetValue(&gTimer, 0, 1) == 0) {
        return;
    }
    if (GetKindIfLive() == PLAIN_ENTRY_KIND_SINGLE_ROW) {
        SetLatestValueAndBeatBestIfLive(gLiveObject != NULL ? gLiveObject->mTargetAmount : 0);
    }
    gTimer = 0;
    gStatus = 1;
    gHandlerFunc = NULL;
}

void AmountSlot::ResetSlot() {
    ClearPresent();
    mTimer = 0;
    mHandlerFunc = &AmountSlot::AdvancePositionToTarget;
}

void AmountSlot::AdvanceHandlerFunc() {
    (this->*mHandlerFunc)();
}

void AmountSlot::DrawIfPresent() {
    if (mPresent == 0) {
        return;
    }
    DrawFixedEntryOnScreen(mPos.mX >> 12, mPos.mY >> 12, -1, -1);
}

void AmountSlot::AdvancePositionToTarget() {
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
}

void AmountSlot::AdvanceToTargetAddAmount() {
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
    PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
    if (distance.mX == 0 && distance.mY == 0) {
        AddToTargetAmountIfLive(1);
        ClearPresent();
        mHandlerFunc = &AmountSlot::AdvancePositionToTarget;
    }
}

void AmountSlot::ClearPresent() {
    mPresent = 0;
}

void AmountSlot::StartMoveFromCornerRemoveAmount(PlaneVector *targetPos) {
    mPresent = 1;
    mPos.mX = 49152;
    mPos.mY = 49152;
    mTargetPos.mX = targetPos->mX;
    mTargetPos.mY = targetPos->mY;
    {
        PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall = distance.ComputeMultiplied(256);
    }
    mSpeedPerCall.mX = mSpeedPerCall.mX < 0 ? -mSpeedPerCall.mX : mSpeedPerCall.mX;
    mSpeedPerCall.mY = mSpeedPerCall.mY < 0 ? -mSpeedPerCall.mY : mSpeedPerCall.mY;
    if (mHandlerFunc != &AmountSlot::AdvanceToTargetAddAmount) {
        RemoveFromTargetAmountIfLive(1);
    }
    mHandlerFunc = &AmountSlot::AdvancePositionToTarget;
}

s32 gAddInProgress;

void AmountSlot::StartRemoval() {
    mTargetPos.mX = 524288;
    {
        PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall = distance.ComputeMultiplied(192);
    }
    mSpeedPerCall.mX = mSpeedPerCall.mX < 0 ? -mSpeedPerCall.mX : mSpeedPerCall.mX;
    mSpeedPerCall.mY = mSpeedPerCall.mY < 0 ? -mSpeedPerCall.mY : mSpeedPerCall.mY;
    mTimer = 20;
    StartSound2(NCS_SE_MGM_COIN_LOST);
    mHandlerFunc = &AmountSlot::AdvanceToTargetThenVerticalMove;
}

void AmountSlot::AdvanceToTargetThenVerticalMove() {
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
    PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
    if (distance.mX == 0 && distance.mY == 0) {
        mHandlerFunc = &AmountSlot::AdvanceVerticalMoveThenRemove;
    }
}

void AmountSlot::AdvanceVerticalMoveThenRemove() {
    s32 removalTimerLength = gRemovalTimerLength;
    s32 verticalSpeedFactor = (-((mTimer - (removalTimerLength >> 1)) << 12)) / removalTimerLength - 1536;
    mPos.mY += MUL_FIXED12_ROUNDED(verticalSpeedFactor, 0x4000);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
        ApproachTargetValue(&gUsedSlotCount, 0, 1);
        ResetSlot();
    }
}

void AmountSlot::StartRemovalFromCorner() {
    RemoveFromTargetAmountIfLive(1);
    mPresent = 1;
    mPos.mX = 49152;
    mPos.mY = 49152;
    mTargetPos.mX = 524288;
    mTargetPos.mY = (-GetScreenGap() - 16) << 12;
    {
        PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall = distance.ComputeMultiplied(192);
    }
    mSpeedPerCall.mX = mSpeedPerCall.mX < 0 ? -mSpeedPerCall.mX : mSpeedPerCall.mX;
    mSpeedPerCall.mY = mSpeedPerCall.mY < 0 ? -mSpeedPerCall.mY : mSpeedPerCall.mY;
    mTimer = 20;
    StartSound2(NCS_SE_MGM_COIN_LOST);
    mHandlerFunc = &AmountSlot::AdvanceApproachTargetPos;
}

void AmountSlot::AdvanceApproachTargetPos() {
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
    PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
    if (distance.mX == 0 && distance.mY == 0) {
        mHandlerFunc = &AmountSlot::AdvanceVerticalMoveThenRemove2;
    }
}

void AmountSlot::AdvanceVerticalMoveThenRemove2() {
    s32 removalTimerLength = gRemovalTimerLength;
    s32 verticalSpeedFactor = (-((mTimer - (removalTimerLength >> 1)) << 12)) / removalTimerLength - 1536;
    mPos.mY += MUL_FIXED12_ROUNDED(verticalSpeedFactor, 0x4000);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
        ApproachTargetValue(&gUsedSlotCount, 0, 1);
        ResetSlot();
    }
}

void AmountSlot::StartAddToAmount() {
    mTargetPos.mX = 49152;
    mTargetPos.mY = 49152;
    {
        PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall = distance.ComputeMultiplied(192);
    }
    mSpeedPerCall.mX = mSpeedPerCall.mX < 0 ? -mSpeedPerCall.mX : mSpeedPerCall.mX;
    mSpeedPerCall.mY = mSpeedPerCall.mY < 0 ? -mSpeedPerCall.mY : mSpeedPerCall.mY;
    mHandlerFunc = &AmountSlot::AdvanceToTargetAddAmountAndRemove;
}

void AmountSlot::AdvanceToTargetAddAmountAndRemove() {
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
    PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
    if (distance.mX == 0 && distance.mY == 0) {
        ApproachTargetValue(&gUsedSlotCount, 0, 1);
        AddToTargetAmountIfLive(1);
        ResetSlot();
    }
}

void AmountSlot::StartMoveToCorner(PlaneVector *startPos) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTimer = 0;
    mPresent = 1;
    mTargetPos.mX = 49152;
    mTargetPos.mY = 49152;
    {
        PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall = distance.ComputeMultiplied(256);
    }
    mSpeedPerCall.mX = mSpeedPerCall.mX < 0 ? -mSpeedPerCall.mX : mSpeedPerCall.mX;
    mSpeedPerCall.mY = mSpeedPerCall.mY < 0 ? -mSpeedPerCall.mY : mSpeedPerCall.mY;
    mHandlerFunc = &AmountSlot::AdvanceAfterTimerToTargetAddAmount;
}
