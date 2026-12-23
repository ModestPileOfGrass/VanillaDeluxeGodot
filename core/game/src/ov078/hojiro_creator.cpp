#include "ov078/hojiro_creator.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/slot_players.h"
#include "ov078/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov078/hojiro.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "main/rect_records.h"
#include "func_step.h"

Process *CreateHojiroCreator() {
    return new HojiroCreator;
}

BOOL LoadHojiroFilesWrapper() {
    LoadHojiroFiles();
    return TRUE;
}

BOOL HojiroCreator::SetCurrentFunc(HojiroCreatorFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void HojiroCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gHojiroCreatorInRectFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL HojiroCreator::IsInsideRect(SlotPlayer *slotPlayer) {
    s32 zoneRect[4];
    FindZoneRectById(mRectId, zoneRect);
    s32 maxX = zoneRect[0] + zoneRect[2];
    s32 minY = zoneRect[1] - zoneRect[3];
    Vector *position = &slotPlayer->mPos;
    if (zoneRect[0] <= position->x && position->x <= maxX && zoneRect[1] >= position->y && position->y >= minY) {
        return TRUE;
    }
    return FALSE;
}

HojiroCreatorFn gHojiroCreatorInRectFuncEntry = &HojiroCreator::AdvanceCreateWhileInRect;

void HojiroCreator::CreateNextRemainingChild() {
    if (mCreateRemaining == 0) {
        return;
    }
    Vector createPos = mCreateBasePos;
    createPos.x += gRemainingOffsetXByIndex[mCreateRemaining - 1];
    createPos.y += gRemainingOffsetYByIndex[mRemainingOffsetYIndex];
    CreateWithStartValues(PROCESS_KIND_COIN, (mUnk_421 << 28) | 6, &createPos, NULL, NULL, NULL);
    mCreateRemaining--;
}

Process *HojiroCreator::CreateChildPairAtRightEdge(SlotPlayer *player) {
    Vector createPos;
    s32 slotIndex = player->mOwnerSlot;
    mPickedRow = ((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15;
    createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x30000;
    createPos.y = gChildStartYByRow[mPickedRow] - gViewTop[slotIndex];
    createPos.z = 0x80000;
    s32 secondChildX = createPos.x + 0x10000;
    s32 secondChildY = createPos.y + gSecondChildOffsetYByRow[mPickedRow];
    u32 param = 2;
    u32 randomValue = ((AdvanceRandomAndSetCaller() & 0x7fff) * 7) >> 15;
    if (randomValue != 4) {
        param |= 0x10;
    } else {
        param |= 0x2010;
    }
    Process *childObject = CreateWithStartValues(PROCESS_KIND_HOJIRO, param, &createPos, NULL, NULL, NULL);
    createPos.x = secondChildX;
    createPos.y = secondChildY;
    CreateWithStartValues(PROCESS_KIND_HOJIRO, 0x1012, &createPos, NULL, NULL, NULL);
    return childObject;
}

void HojiroCreator::CreateChildPairWhenTimerEnds(SlotPlayer *player, s32 slotIndex) {
    if (slotIndex == 0) {
        if (mFirstCreateTimer != 0) {
            mFirstCreateTimer--;
            return;
        }
        CreateChildPairAtRightEdge(player);
        mFirstCreateTimer = gCreateTimerValues[mCreateCount & 7];
        mCreateCount++;
    } else {
        if (mSecondCreateTimer != 0) {
            mSecondCreateTimer--;
            return;
        }
        CreateChildPairAtRightEdge(player);
        mSecondCreateTimer = gCreateTimerValues[mCreateCount & 7];
        mCreateCount++;
    }
}

BOOL HojiroCreator::AdvanceCreateWhileInRect() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mFirstCreateTimer = 0;
        mSecondCreateTimer = 0;
        mCreateCount = 0;
        mUnk_410 = 0;
        mUnk_414 = 0;
    } else if (step != FUNC_STEP_EXIT) {
        if (GetSlotCount() == 1) {
            SlotPlayer *currentPlayer = GetCurrentSlotObject();
            if (IsInsideRect(currentPlayer) != 0) {
                CreateChildPairWhenTimerEnds(currentPlayer, 0);
            }
        } else {
            SlotPlayer *secondPlayer;
            SlotPlayer *firstPlayer = GetObjectBySlot(0);
            secondPlayer = GetObjectBySlot(1);
            if (mCreatePerSlot == 0) {
                u8 playerMask = 0;
                if (firstPlayer != NULL) {
                    if (IsInsideRect(firstPlayer) != 0) {
                        playerMask |= 1;
                    }
                }
                if (secondPlayer != NULL) {
                    if (IsInsideRect(secondPlayer) != 0) {
                        playerMask |= 2;
                    }
                }
                if (playerMask == 3) {
                    if (firstPlayer->mPos.x > secondPlayer->mPos.x) {
                        CreateChildPairWhenTimerEnds(firstPlayer, 0);
                    } else {
                        CreateChildPairWhenTimerEnds(secondPlayer, 0);
                    }
                } else if ((playerMask & 1) != 0) {
                    CreateChildPairWhenTimerEnds(firstPlayer, 0);
                } else if ((playerMask & 2) != 0) {
                    CreateChildPairWhenTimerEnds(secondPlayer, 0);
                }
            } else {
                if (IsInsideRect(firstPlayer) != 0) {
                    CreateChildPairWhenTimerEnds(firstPlayer, 0);
                }
                if (IsInsideRect(secondPlayer) != 0) {
                    CreateChildPairWhenTimerEnds(secondPlayer, 1);
                }
            }
        }
    }
    return TRUE;
}

s32 HojiroCreator::TryInitOnCreate() {
    mRectId = mCreationParam >> 8;
    mVisible = 0;
    mPendingReactions = 1;
    mCreateRemaining = 0;
    mRemainingOffsetYIndex = 0;
    mUnk_421 = 0;
    mPickedRow = 0;
    SetCurrentFunc(&gHojiroCreatorInRectFuncEntry);
    return TRUE;
}

void HojiroCreator::RequestEndIfNoPlayerInZone() {
    if (GetSlotCount() == 1) {
        SlotPlayer *player = GetObjectBySlot(gOwnParticipantIndex);
        if ((player)->mContainingRectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
    } else {
        u8 firstSlotValue = (GetObjectBySlot(0))->mContainingRectId;
        u8 secondSlotValue = (GetObjectBySlot(1))->mContainingRectId;
        if (firstSlotValue == mContainingRectId) {
            return;
        }
        if (secondSlotValue == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
    }
}

s32 HojiroCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    CreateNextRemainingChild();
    RequestEndIfNoPlayerInZone();
    return TRUE;
}

ProcessKindRecord gHojiroCreatorRecord = {{CreateHojiroCreator, 0x3d, 0x4b}, LoadHojiroFilesWrapper};
const s32 gRemainingOffsetXByIndex[3] = {0x40000, 0x30000, 0x20000};
const s32 gRemainingOffsetYByIndex[3] = {-0x28000, 0x38000, 0x38000};
const s32 gChildStartYByRow[3] = {-0x40000, -0xb0000, -0x80000};
const s32 gSecondChildOffsetYByRow[3] = {-0x60000, 0x60000, 0x60000};
const u16 gCreateTimerValues[8] = {0xf0, 0xf0, 0xb4, 0xf0, 0xf0, 0xf0, 0xf0, 0x78};
