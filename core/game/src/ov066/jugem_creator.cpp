#include "ov066/jugem_creator.h"
#include "main/sound_requests.h"
#include "ov066/common.h"
#include "ov066/jugem.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov000/reactive_object.h"
#include "ov042/common.h"
#include "ov042/togezo.h"
#include "main/connection_callback_queue.h"
#include "main/rect_records.h"
#include "func_step.h"
Process *CreateJugemCreator(void) {
    return new JugemCreator;
}

BOOL LoadJugemAndTogezoFilesWrapper(void) {
    LoadJugemAndTogezoFiles();
    return TRUE;
}

BOOL JugemCreator::SetCurrentFunc(JugemCreatorFn *newFuncEntry) {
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

void JugemCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gJugemCreatorInRectFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL JugemCreator::IsInsideRect(SlotPlayer *slotPlayer) {
    s32 zoneRect[4];
    FindZoneRectById(mRectId, zoneRect);
    s32 rectRightX = zoneRect[0] + zoneRect[2];
    s32 rectLowerY = zoneRect[1] - zoneRect[3];
    Vector *playerPos = &slotPlayer->mPos;
    if (zoneRect[0] <= playerPos->x && playerPos->x <= rectRightX && zoneRect[1] >= playerPos->y &&
        playerPos->y >= rectLowerY) {
        return TRUE;
    }
    return FALSE;
}

ReactiveObject *JugemCreator::CreateChildAtRightEdge(SlotPlayer *player) {
    Vector createPos(0, mPos.y, 0x80000);
    s32 slotIndex = player->mOwnerSlot;
    u32 param = mChildParam | 0x110;
    if (mCreatePerSlot == 0) {
        param = param | 0x2000;
    } else {
        param = param | slotIndex << 12;
    }
    createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x8000;
    Jugem *createdObject = (Jugem *) CreateObjectByKind(0x28, param, &createPos);
    if (createdObject != NULL) {
        createdObject->mCreatorObjectId = mId;
    }
    return createdObject;
}

void JugemCreator::CreateChildWhenAbsentAndTimerEnds(SlotPlayer *player, s32 slotIndex) {
    if (mFirstTimer != 0) {
        return;
    }
    if (slotIndex == 0) {
        if (mFirstChild != NULL) {
            return;
        }
        if (mFirstCreateTimer != 0) {
            mFirstCreateTimer--;
            return;
        }
        mFirstChildId = CreateChildAtRightEdge(player)->mId;
        mFirstCreateTimer = 0x80;
    } else {
        if (mSecondChild != NULL) {
            return;
        }
        if (mSecondCreateTimer != 0) {
            mSecondCreateTimer--;
            return;
        }
        mSecondChildId = CreateChildAtRightEdge(player)->mId;
        mSecondCreateTimer = 0x80;
    }
}

void JugemCreator::SetChildFlagIfNotNull(ReactiveObject *childObject) {
    if (childObject != NULL) {
        childObject->mUnk_2ca = 1;
    }
}

BOOL JugemCreator::AdvanceCreateWhileInRect() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mFirstCreateTimer = 0;
        mSecondCreateTimer = 0;
        mFirstTimer = 0;
        mFirstChildId = 0;
        mSecondChildId = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mFirstChild = FindObjectById<ReactiveObject>(mFirstChildId);
        if (GetSlotCount() == 1) {
            SlotPlayer *currentPlayer = GetCurrentSlotObject();
            if (IsInsideRect(currentPlayer) != 0) {
                CreateChildWhenAbsentAndTimerEnds(currentPlayer, 0);
            } else {
                SetChildFlagIfNotNull(mFirstChild);
            }
        } else {
            mSecondChild = FindObjectById<ReactiveObject>(mSecondChildId);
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
                        CreateChildWhenAbsentAndTimerEnds(firstPlayer, 0);
                    } else {
                        CreateChildWhenAbsentAndTimerEnds(secondPlayer, 0);
                    }
                } else if (playerMask & 1) {
                    CreateChildWhenAbsentAndTimerEnds(firstPlayer, 0);
                } else if (playerMask & 2) {
                    CreateChildWhenAbsentAndTimerEnds(secondPlayer, 0);
                } else {
                    SetChildFlagIfNotNull(mFirstChild);
                }
            } else {
                if (IsInsideRect(firstPlayer) != 0) {
                    CreateChildWhenAbsentAndTimerEnds(firstPlayer, 0);
                } else {
                    SetChildFlagIfNotNull(mFirstChild);
                }
                if (IsInsideRect(secondPlayer) != 0) {
                    CreateChildWhenAbsentAndTimerEnds(secondPlayer, 1);
                } else {
                    SetChildFlagIfNotNull(mSecondChild);
                }
            }
        }
    }
    return TRUE;
}

s32 JugemCreator::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mCreatePerSlot = creationValue & 0xf;
    mChildParam = (creationValue >> 4) & 0xf;
    mRectId = creationValue >> 8;
    mVisible = 0;
    mPendingReactions = 1;
    SetCurrentFunc(&gJugemCreatorInRectFuncEntry);
    return TRUE;
}

void JugemCreator::RequestEndIfNoPlayerInZone() {
    if (GetSlotCount() == 1) {
        u8 inputSlotValue = GetObjectBySlot(gOwnParticipantIndex)->mContainingRectId;
        if (inputSlotValue == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
        return;
    }
    u8 firstSlotValue = GetObjectBySlot(0)->mContainingRectId;
    u8 secondSlotValue = GetObjectBySlot(1)->mContainingRectId;
    if (firstSlotValue != mContainingRectId && secondSlotValue != mContainingRectId) {
        RequestEndAndAdjustEntry(1);
    }
}

s32 JugemCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfNoPlayerInZone();
    return TRUE;
}

ProcessKindRecord gJugemCreatorRecord = {{CreateJugemCreator, 0x3b, 0x49}, LoadJugemAndTogezoFilesWrapper};
JugemCreatorFn gJugemCreatorInRectFuncEntry = &JugemCreator::AdvanceCreateWhileInRect;
