#include "ov022/goomba_or_bombhei_creator.h"
#include "autoload_2/process_kinds.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "timing.h"
#include "func_step.h"

GoombaOrBombheiCreatorFn gGoombaOrBombheiCreatorHandler = &GoombaOrBombheiCreator::AdvanceCreateOnTimerOrEnd;

ProcessKindRecord gGoombaOrBombheiCreatorRecord = {{CreateGoombaOrBombheiCreator, 0x40, 0x4e},
                                                   LoadGoombaOrBombheiCreatorFiles};

Process *CreateGoombaOrBombheiCreator() {
    return new GoombaOrBombheiCreator;
}

BOOL LoadGoombaOrBombheiCreatorFiles() {
    AcquireHeapFileInActiveSlots(0xc70904d1, 0);
    AcquireHeapFileInActiveSlots(0xc70804d0, 0);
    return TRUE;
}

BOOL GoombaOrBombheiCreator::SetCurrentFunc(const GoombaOrBombheiCreatorFn *newFuncEntry) {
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

void GoombaOrBombheiCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gGoombaOrBombheiCreatorHandler);
    }
    (this->*(*mCurrentFuncEntry))();
}

void GoombaOrBombheiCreator::CreateGoombaUnlessAtLimit() {
    if (CountByRegisteredId(this, 0x53) >= 8) {
        return;
    }
    u32 creationValue = mFacing << 4;
    Vector createPos(mPos);
    createPos.x = createPos.x + gGoombaCreateOffsetXByFacing[mFacing];
    createPos.y = createPos.y + gGoombaCreateOffsetYByFacing[mFacing];
    CreateObjectByKind(0x94, creationValue | 2, &createPos);
}

void GoombaOrBombheiCreator::CreateBombheiUnlessAtLimit() {
    if (CountByRegisteredId(this, PROCESS_KIND_BOMBHEI) >= 8) {
        return;
    }
    u32 creationValue = mFacing | 0x40000000;
    Vector createPos(mPos);
    createPos.x = createPos.x + gBombheiCreateOffsetXByFacing[mFacing];
    createPos.y = createPos.y + gBombheiCreateOffsetYByFacing[mFacing];
    createPos.z = -0x100000;
    CreateObjectByKind(0x1c, creationValue, &createPos);
}

BOOL GoombaOrBombheiCreator::AdvanceCreateOnTimerOrEnd() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTimer = FRAMES_PER_SECOND;
        mTimerTableIndex = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (GetTileValueAtFixedPos(mPos.x + 0x8000, mPos.y - 0x8000) == 0) {
            RequestEndAndAdjustEntry(1);
            return TRUE;
        }
        s32 horizontalOffset;
        s32 verticalOffset;
        FindNearestSlotObject(&horizontalOffset, &verticalOffset);
        if (mFacing == FACING_RIGHT) {
            s32 horizontalDistance = horizontalOffset;
            if (horizontalDistance < 0) {
                horizontalDistance = -horizontalDistance;
            }
            if (horizontalDistance < 28) {
                return TRUE;
            }
        } else if (mFacing == 2) {
            if (verticalOffset < 24 && verticalOffset > -15 && (u32) (horizontalOffset + 25) <= 1) {
                return TRUE;
            }
        } else if (mFacing == 3) {
            if (verticalOffset < 24 && verticalOffset > -15 && (u32) (horizontalOffset - 24) <= 1) {
                return TRUE;
            }
        }
        if (gSurfaceInitValueBySlot[gCurrentSlot] == 2) {
            if (mPos.y - 0x18000 < gSurfaceHeights[gCurrentSlot]) {
                RequestEndAndAdjustEntry(1);
                return TRUE;
            }
        }
        if (mTimer != 0) {
            mTimer--;
        }
        if (mTimer == 0) {
            if (mKind != 0) {
                mTimer = 0x153;
                CreateBombheiUnlessAtLimit();
            } else {
                mTimerTableIndex++;
                if (mTimerTableIndex >= 3) {
                    mTimerTableIndex = 0;
                }
                mTimer = gGoombaOrBombheiCreatorTimers[mTimerTableIndex];
                CreateGoombaUnlessAtLimit();
            }
        }
    }
    return TRUE;
}

s32 GoombaOrBombheiCreator::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mFacing = creationValue & 0xf;
    mKind = (creationValue >> 4) & 0xf;
    mVisible = 0;
    mPendingReactions = 1;
    mCenterOffset.x = 0x10000;
    mCenterOffset.y = -0x10000;
    mCenterOffset.z = 0;
    SetCurrentFunc(&gGoombaOrBombheiCreatorHandler);
    return TRUE;
}

s32 GoombaOrBombheiCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    return TRUE;
}

const u16 gGoombaOrBombheiCreatorTimers[4] = {0x71, 0x71, 0xe2, 0};
const s32 gBombheiCreateOffsetYByFacing[4] = {-0x10000, -0x20000, -0x18000, -0x18000};
const s32 gGoombaCreateOffsetYByFacing[4] = {-0x10000, -0x20000, -0x18000, -0x18000};
const s32 gGoombaCreateOffsetXByFacing[4] = {0x10000, 0x10000, 0x8000, 0x18000};
const s32 gBombheiCreateOffsetXByFacing[4] = {0x10000, 0x10000, 0x8000, 0x18000};
