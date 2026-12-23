#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "ov100/common.h"
#include "ov100/lift_line_set.h"

LiftLineSet::~LiftLineSet() {}

void LiftLineSet::SetupFromTable(const StopTable *table, AngleLine *line) {
    mTable = table;
    mLines = line;
    const StopRecord *row = table->mRecords;
    AngleLine *linesEnd = line + table->mCount;
    for (; line < linesEnd; line++) {
        line->SetupFromArgs(this, 0, 0, row->mSideOffset, row->mEndDistance, row->mStartDistance, row->mAngle, 0, NULL);
        line->mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
        line->mLineFlags |= POINT_LINE_FLAG_NO_END_EXTENSION | POINT_LINE_FLAG_NO_START_EXTENSION;
        row++;
    }
}

void LiftLineSet::ClearLinesPointer() {
    mLines = NULL;
}

s32 LiftLineSet::TryInitOnCreate() {
    mPendingReactions = 1;
    mRemoveFromListPending = 1;
    mTable = &gLiftLineSetEmptyStopTable;
    mLines = NULL;
    mIsActive = 0;
    PlaneVector followerPos(mPos.x, mPos.y);
    mTileFollower.InitAtPosWithSpeed(&followerPos, 0, 0);
    return TRUE;
}

SlotPlayer **LiftLineSet::UpdateRiders() {
    SlotPlayer **rider = mRiders;
    SlotPlayer **ridersEnd = rider + 2;
    do {
        *rider = NULL;
        rider++;
    } while (rider < ridersEnd);
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + mTable->mCount;
    for (; line < linesEnd; line++) {
        for (LineAttachment *attachment = line->mFirstRider; attachment != NULL; attachment = attachment->mNextObject) {
            ColliderObject *owner = attachment->mOwner;
            if (owner->mGroup == 1) {
                u32 ownerSlot = owner->mOwnerSlot;
                if (ownerSlot < 2) {
                    mRiders[ownerSlot] = (SlotPlayer *) owner;
                }
            }
        }
    }
    return mRiders;
}

BOOL LiftLineSet::AdvanceNormalState() {
    const StopRecord *row = mTable->mRecords;
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + mTable->mCount;
    for (; line < linesEnd; line++) {
        if (mIsActive != 0) {
            s16 angle = row->mAngle + mRotation.mAngleZ;
            if (angle >= -0x3f00 && angle <= 0x3f00) {
                line->AddToList();
                line->mAngle = angle;
                line->RefreshPointsFromOwner();
            } else {
                line->RemoveFromList();
            }
        } else {
            line->RemoveFromList();
        }
        row++;
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 LiftLineSet::Release() {
    if (mRemoveFromListPending != 0) {
        AngleLine *line = mLines;
        if (line != NULL) {
            AngleLine *linesEnd = line + mTable->mCount;
            for (; line < linesEnd; line++) {
                line->RemoveFromList();
            }
        }
        mRemoveFromListPending = 0;
        return FALSE;
    }
    return TRUE;
}

const StopTable gLiftLineSetEmptyStopTable = {NULL, 0};
