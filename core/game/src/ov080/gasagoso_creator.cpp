#include "ov080/gasagoso_creator.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov080/gasagoso.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/common.h"
#include "neighbor_slope_rules.h"
#include "ov080/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/connection_callback_queue.h"
#include "main/rect_records.h"
#include "func_step.h"

Process *CreateGasagosoCreator() {
    return new GasagosoCreator();
}

BOOL LoadGasagosoFilesWrapper() {
    LoadGasagosoFiles();
    return TRUE;
}

BOOL GasagosoCreator::SetCurrentFunc(GasagosoCreatorFn *newFuncEntry) {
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

void GasagosoCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gGasagosoCreatorInRectFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL GasagosoCreator::IsInsideRect(SlotPlayer *slotPlayer) {
    s32 zoneRect[4];
    FindZoneRectById(mRectId, zoneRect);
    s32 minX = zoneRect[0];
    s32 maxX = minX + zoneRect[2];
    s32 maxY = zoneRect[1];
    s32 minY = maxY - zoneRect[3];
    Vector *position = &slotPlayer->mPos;
    if (minX <= position->x && position->x <= maxX && maxY >= position->y && position->y >= minY) {
        return TRUE;
    }
    return FALSE;
}

Process *GasagosoCreator::CreateChildPairNearPlayer(SlotPlayer *player) {
    if (CountByRegisteredId(this, PROCESS_KIND_GASAGOSO) >= 6) {
        return NULL;
    }
    Vector createPos;
    s8 slotIndex = player->mOwnerSlot;
    Vector *pos = &player->mPos;
    Vector playerPos(*pos);
    createPos.x = player->mPos.x + 0x80000;
    createPos.y = gGasagosoCreatorFirstChildY[mCreateCount & 3] - gViewTop[slotIndex];
    createPos.z = 0x80000;
    s32 secondHorizontal;
    if (playerPos.y >= -0x268000) {
        secondHorizontal = player->mPos.x - 0x40000;
    } else {
        secondHorizontal = player->mPos.x;
    }
    s32 secondVertical = gGasagosoCreatorSecondChildY[mCreateCount & 3] - gViewTop[slotIndex];
    Process *firstChild = CreateWithStartValues(PROCESS_KIND_GASAGOSO, 0x10000041, &createPos, NULL, NULL, NULL);
    createPos.x = secondHorizontal;
    createPos.y = secondVertical;
    CreateWithStartValues(PROCESS_KIND_GASAGOSO, 0x10000041, &createPos, NULL, NULL, NULL);
    return firstChild;
}

void GasagosoCreator::CreateChildPairWhenTimerEnds(SlotPlayer *player, s32 isSecondTimer) {
    if (isSecondTimer == 0) {
        if (mFirstCreateTimer != 0) {
            mFirstCreateTimer = mFirstCreateTimer - 1;
            return;
        }
        CreateChildPairNearPlayer(player);
        mFirstCreateTimer = gGasagosoCreatorCreateTimers[mCreateCount & 7];
        mCreateCount = mCreateCount + 1;
    } else {
        if (mSecondCreateTimer != 0) {
            mSecondCreateTimer = mSecondCreateTimer - 1;
            return;
        }
        CreateChildPairNearPlayer(player);
        mSecondCreateTimer = gGasagosoCreatorCreateTimers[mCreateCount & 7];
        mCreateCount = mCreateCount + 1;
    }
}

BOOL GasagosoCreator::AdvanceCreateWhileInRect() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mFirstCreateTimer = 0;
        mSecondCreateTimer = 0;
        mCreateCount = 0;
    } else if (step != FUNC_STEP_EXIT) {
        SlotPlayer *slotObject;
        SlotPlayer *slotOneObject;
        if (GetSlotCount() == 1) {
            slotObject = GetCurrentSlotObject();
            if (IsInsideRect(slotObject) != 0) {
                CreateChildPairWhenTimerEnds(slotObject, 0);
            }
        } else {
            slotObject = GetObjectBySlot(0);
            slotOneObject = GetObjectBySlot(1);
            if (mIsSecondTimerUsed == 0) {
                u8 insideMask = 0;
                if (slotObject != NULL && IsInsideRect(slotObject) != 0) {
                    insideMask |= 1;
                }
                if (slotOneObject != NULL && IsInsideRect(slotOneObject) != 0) {
                    insideMask = insideMask | 2;
                }
                if (insideMask == 3) {
                    if (slotObject->mPos.x > slotOneObject->mPos.x) {
                        CreateChildPairWhenTimerEnds(slotObject, 0);
                    } else {
                        CreateChildPairWhenTimerEnds(slotOneObject, 0);
                    }
                } else if ((insideMask & 1) != 0) {
                    CreateChildPairWhenTimerEnds(slotObject, 0);
                } else if ((insideMask & 2) != 0) {
                    CreateChildPairWhenTimerEnds(slotOneObject, 0);
                }
            } else {
                if (IsInsideRect(slotObject) != 0) {
                    CreateChildPairWhenTimerEnds(slotObject, 0);
                }
                if (IsInsideRect(slotOneObject) != 0) {
                    CreateChildPairWhenTimerEnds(slotOneObject, 1);
                }
            }
        }
    }
    return TRUE;
}

s32 GasagosoCreator::TryInitOnCreate() {
    mRectId = mCreationParam >> 8;
    mVisible = 0;
    mPendingReactions = 1;
    SetCurrentFunc(&gGasagosoCreatorInRectFuncEntry);
    return TRUE;
}

void GasagosoCreator::RequestEndIfNoPlayerInZone() {
    if (GetSlotCount() == 1) {
        u8 ownRectId = GetObjectBySlot(gOwnParticipantIndex)->mContainingRectId;
        if (ownRectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
    } else {
        u8 slotZeroRectId = GetObjectBySlot(0)->mContainingRectId;
        u8 slotOneRectId = GetObjectBySlot(1)->mContainingRectId;
        if (slotZeroRectId == mContainingRectId) {
            return;
        }
        if (slotOneRectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
    }
}

s32 GasagosoCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfNoPlayerInZone();
    return TRUE;
}

GasagosoCreatorFn gGasagosoCreatorInRectFuncEntry = &GasagosoCreator::AdvanceCreateWhileInRect;

const s32 gGasagosoCreatorFirstChildY[4] = {0x20000, 0x10000, 0x20000, 0x20000};
const u16 gGasagosoCreatorCreateTimers[8] = {0xf0, 0x12c, 0xf0, 0x12c, 0xf0, 0xb4, 0xf0, 0x12c};
const s32 gGasagosoCreatorSecondChildY[4] = {0x20000, 0x20000, 0x18000, 0x10000};
ProcessKindRecord gGasagosoCreatorRecord = {{CreateGasagosoCreator, 0x3f, 0x4d}, LoadGasagosoFilesWrapper};
