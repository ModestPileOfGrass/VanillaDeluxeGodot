#include "coop.h"  // PORT: coop
#include "ov117/w_ben.h"
#include "ov117/i_dokan_yajirushi.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/view_bounds_checks.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov117/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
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
#include "main/file_slot_loading.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadTriple[3] = {1, 2, 3};
static inline void SetHasContactBelowFacing4(WBen *wben) {
    if (wben->mCurrentFunc == &WBen::AdvanceUntilContactThenRotate) {
        if (wben->mFacing < 4) {
            wben->mHasContact = 1;
        }
    }
}

static inline BOOL IsCurrentFuncDifferent(WBenFn *first, WBenFn *second) {
    return *first != *second;
}

const ColliderParams gWBenFacing4ColliderParams = {
    0x18000, -0x4000, 0x10000, 0xc000, 4, 0, 3, 0, 0, (ColliderContactFn) ResolveWBenContact};

const ColliderParams gWBenFacing6ColliderParams = {
    -0x18000, -0x4000, 0x10000, 0xc000, 4, 0, 3, 0, 0, (ColliderContactFn) ResolveWBenContact};

ProcessKindRecord gWBenRecord = {{CreateWBen, 0xd5, 0x103}, LoadWBenFiles};

static inline BOOL SetHasContactAtFacing4Or6(Collider *collider) {
    WBen *owner = (WBen *) collider->mOwner;
    WBenFn contactFunc = &WBen::AdvanceUntilContactThenRotate;
    BOOL isContactFuncCurrent = !IsCurrentFuncDifferent(&owner->mCurrentFunc, &contactFunc);
    if (isContactFuncCurrent) {
        if (owner->mFacing == 4 || owner->mFacing == 6) {
            owner->mHasContact = 1;
        }
    }
    return TRUE;
}

Process *CreateWBen(void) {
    return new WBen;
}

BOOL LoadWBenFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_BEN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_BEN_01_NSBMD, 0);
    return TRUE;
}

BOOL WBen::TryCreateModelsOrLocateTexture() {
    if (!mModels[0].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_BEN_NSBMD), 0, 0)) {
        return FALSE;
    }
    return mModels[1].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_BEN_01_NSBMD), 0, 0) ? 1 : 0;
}

void ResolveWBenTopContact(WBen *wben, ReactiveObject *reactiveObject) {
    BOOL isReactiveObjectGroup = reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (isReactiveObjectGroup) {
        return;
    }
    if (wben->mFacing == 5 || wben->mFacing == 7) {
        wben->mHasContact = 1;
    }
}

void NopWBenUndersideContact(WBen *wben, ReactiveObject *reactiveObject) {
    BOOL isReactiveObjectGroup = reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (isReactiveObjectGroup) {
        return;
    }
}

void ResolveWBenSideContact(WBen *wben, ReactiveObject *reactiveObject) {
    BOOL isReactiveObjectGroup = reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (isReactiveObjectGroup) {
        return;
    }
    SetHasContactBelowFacing4(wben);
}

BOOL ResolveWBenContact(Collider *collider, Collider *unusedCollider) {
    return SetHasContactAtFacing4Or6(collider);
}

BOOL WBen::SetCurrentFunc(WBenFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_ENTER;
            (this->*mCurrentFunc)(funcArgument);
        }
    }
    return TRUE;
}

BOOL WBen::AdvanceUntilContactThenRotate(s32 funcArgument) {
    s16 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mHasContact != 0) {
            PlaneVector nearestOffset;
            FindNearestSlotObject(&nearestOffset.mX, &nearestOffset.mY);
            Vector *nullVector = NULL;
            s32 shouldRotateAway = 0;
            switch (mFacing) {
                case 0:
                    if (nearestOffset.mX < 0) {
                        shouldRotateAway = 1;
                    }
                    break;
                case 1:
                    if (nearestOffset.mX > 0) {
                        shouldRotateAway = 1;
                    }
                    break;
                case 2:
                    if (nearestOffset.mX < 0) {
                        shouldRotateAway = 1;
                    }
                    break;
                case 3:
                    if (nearestOffset.mX > 0) {
                        shouldRotateAway = 1;
                    }
                    break;
                case 4:
                case 6:
                    shouldRotateAway = 1;
                    mBounds.SetLocalBoundsFromInts(-0x8000, 0x2a000, 0x8000, 0, nullVector);
                    break;
                case 5:
                    if (nearestOffset.mX > 10 && nearestOffset.mX <= 45 && nearestOffset.mY > 0) {
                        shouldRotateAway = 1;
                        mBounds.SetLocalBoundsFromInts(-0x8000, 0, 0x8000, -0x28000, nullVector);
                    }
                    break;
                case 7:
                    if (nearestOffset.mX < -8 && nearestOffset.mX > -56 && nearestOffset.mY > 0) {
                        shouldRotateAway = 1;
                        mBounds.SetLocalBoundsFromInts(-0x8000, 0, 0x8000, -0x28000, nullVector);
                    }
                    break;
            }
            if (shouldRotateAway != 1) {
                mHasContact = 0;
            } else {
                SetCurrentFunc(&WBen::AdvanceRotateAway, 0);
                mHasContact = 0;
            }
        }
    }
    return TRUE;
}

BOOL WBen::AdvanceRotateAway(s32 funcArgument) {
    s16 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        switch (mFacing) {
            case 0:
            case 2:
                mBounds.SetLocalBoundsFromInts(0, 0x8000, 0x2a000, -0x8000, NULL);
                break;
            case 1:
            case 3:
                mBounds.SetLocalBoundsFromInts(-0x2a000, 0x8000, 0, -0x8000, NULL);
                break;
        }
    } else {
        switch (mFacing) {
            case 0:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x400;
                if (mRotation.mAngleZ <= -0x4000) {
                    mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 1:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x400;
                if (mRotation.mAngleZ >= 0x4000) {
                    mRotation.mAngleZ = ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 2:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x400;
                if (mRotation.mAngleZ >= -0x4000) {
                    mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 3:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x400;
                if (mRotation.mAngleZ <= 0x4000) {
                    mRotation.mAngleZ = ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 4:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
                if (mRotation.mAngleZ >= 0) {
                    mRotation.mAngleZ = 0;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 5:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
                if ((u16) mRotation.mAngleZ <= 0x8000) {
                    mRotation.mAngleZ = -ANGLE_HALF_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 6:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
                if (mRotation.mAngleZ <= 0) {
                    mRotation.mAngleZ = 0;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
            case 7:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
                if ((u16) mRotation.mAngleZ >= 0x8000) {
                    mRotation.mAngleZ = -ANGLE_HALF_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilNearestOutOfRange, 0);
                }
                break;
        }
    }
    return TRUE;
}

BOOL WBen::AdvanceUntilNearestOutOfRange(s32 funcArgument) {
    s16 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        StartSoundId(SE_OBJ_FLIPPER, &mPos);
        mSavedRotation.mAngleZ = mRotation.mAngleZ;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        PlaneVector nearestOffset;
        FindNearestSlotObject(&nearestOffset.mX, &nearestOffset.mY);
        s8 power = ((SlotPlayer *) coop_near_player())->mPower;  // PORT: coop, was GetObjectBySlot(0)
        s32 verticalLimit = 0x40;
        if (power == 3) {
            verticalLimit = 0x50;
        }
        s32 isOutOfRange = 0;
        s32 distanceVertical;
        switch (mFacing) {
            case 0:
                if (nearestOffset.mX >= -0x10 && nearestOffset.mX <= 0x35) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= verticalLimit) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 1:
                if (nearestOffset.mX >= -0x32 && nearestOffset.mX <= 0x12) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= verticalLimit) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 2:
                if (nearestOffset.mX >= -0x10 && nearestOffset.mX <= 0x35) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= 0x40) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 3:
                if (nearestOffset.mX >= -0x32 && nearestOffset.mX <= 0x12) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= 0x40) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 4:
                if (nearestOffset.mX >= -0x10 && nearestOffset.mX <= 0x35) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= 0x40) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 5:
                if (nearestOffset.mX >= -0x10 && nearestOffset.mX <= 0x35) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= 0x40) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 6:
                if (nearestOffset.mX >= -0x32 && nearestOffset.mX <= 0x12) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= 0x40) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
            case 7:
                if (nearestOffset.mX >= -0x32 && nearestOffset.mX <= 0x12) {
                    distanceVertical = nearestOffset.mY;
                    if (distanceVertical < 0) {
                        distanceVertical = -distanceVertical;
                    }
                    if (distanceVertical <= 0x40) {
                        break;
                    }
                }
                isOutOfRange = 1;
                break;
        }
        if (isOutOfRange == 1) {
            SetCurrentFunc(&WBen::AdvanceQuiver, 0);
        }
    }
    return TRUE;
}

BOOL WBen::AdvanceQuiver(s32 funcArgument) {
    s16 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mTimer = 4;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mRotation.mAngleZ = mSavedRotation.mAngleZ;
    } else {
        if (mTimer & 1) {
            mRotation.mAngleZ = mSavedRotation.mAngleZ + 0x200;
        } else {
            mRotation.mAngleZ = mSavedRotation.mAngleZ - 0x200;
        }
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&WBen::AdvanceRotateBack, 0);
        }
    }
    return TRUE;
}

BOOL WBen::AdvanceRotateBack(s32 funcArgument) {
    s16 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        switch (mFacing) {
            case 0:
            case 1:
                mBounds.SetLocalBoundsFromInts(-0x8000, 0x2a000, 0x8000, 0, NULL);
                break;
            case 2:
            case 3:
                mBounds.SetLocalBoundsFromInts(-0x8000, 0, 0x8000, -0x28000, NULL);
                break;
            case 4:
                mBounds.SetLocalBoundsFromInts(0, 0x8000, 0x2a000, 0x2000, NULL);
                break;
            case 5:
                mBounds.SetLocalBoundsFromInts(0, 0x8000, 0x2a000, -0x8000, NULL);
                break;
            case 6:
                mBounds.SetLocalBoundsFromInts(-0x2a000, 0x8000, 0, 0x2000, NULL);
                break;
            case 7:
                mBounds.SetLocalBoundsFromInts(-0x2a000, 0x8000, 0, -0x8000, NULL);
                break;
        }
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mSavedRotation.mAngleZ = mRotation.mAngleZ;
        StartSoundId(SE_OBJ_FLIPPER, &mPos);
    } else {
        switch (mFacing) {
            case 0:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
                if (mRotation.mAngleZ >= 0) {
                    mRotation.mAngleZ = 0;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 1:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
                if (mRotation.mAngleZ <= 0) {
                    mRotation.mAngleZ = 0;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 2:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
                if ((u16) mRotation.mAngleZ <= 0x8000) {
                    mRotation.mAngleZ = -ANGLE_HALF_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 3:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
                if ((u16) mRotation.mAngleZ >= 0x8000) {
                    mRotation.mAngleZ = -ANGLE_HALF_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 4:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
                if (mRotation.mAngleZ <= -0x4000) {
                    mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 5:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
                if (mRotation.mAngleZ >= -0x4000) {
                    mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 6:
                mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
                if (mRotation.mAngleZ >= 0x4000) {
                    mRotation.mAngleZ = ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
            case 7:
                mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
                if (mRotation.mAngleZ <= 0x4000) {
                    mRotation.mAngleZ = ANGLE_QUARTER_TURN;
                    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
                }
                break;
        }
    }
    return TRUE;
}

BOOL WBen::AdvanceNormalState() {
    (this->*mCurrentFunc)(0);
    RequestEndIfOutOfBounds(0);
    mHasContact = 0;
    mBounds.RefreshBounds();
    return TRUE;
}

s32 WBen::DrawObject() {
    Vector pos = mPos;
    WriteTranslationMatrix(&gScratchMatrix, pos.x, pos.y, pos.z);
    ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mModels[mModelIndex].mDrawMatrix = gScratchMatrix;
    mModels[mModelIndex].DrawWithScale(&mScale);
    return TRUE;
}

s32 WBen::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    WBenCreationView creationValue;
    creationValue.mWord = mCreationParam;
    mFacing = creationValue.mFields.mFacing;
    mPos.z = 0x60000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    switch (mFacing) {
        case 1:
            mPos.x = mPos.x - 0x1000;
        case 0:
            mBounds.InitWithBounds(this, -0x8000, 0x2a000, 0x8000, 0, ResolveWBenTopContact,
                                   (BoundsContactFn) NopWBenUndersideContact, (BoundsContactFn) ResolveWBenSideContact,
                                   0, 0, NULL);
            mRotation.mAngleZ = 0;
            mModelIndex = mFacing & 1;
            break;
        case 2:
        case 3:
            mPos.y = mPos.y + 0x1000;
            mBounds.InitWithBounds(this, -0x8000, 0, 0x8000, -0x28000, ResolveWBenTopContact,
                                   (BoundsContactFn) NopWBenUndersideContact, (BoundsContactFn) ResolveWBenSideContact,
                                   0, 0, NULL);
            mRotation.mAngleZ = -ANGLE_HALF_TURN;
            mModelIndex = (mFacing & 1) ^ 1;
            break;
        case 4:
            mBounds.InitWithBounds(this, 0, 0x8000, 0x2a000, 0x2000, ResolveWBenTopContact,
                                   (BoundsContactFn) NopWBenUndersideContact, (BoundsContactFn) ResolveWBenSideContact,
                                   0, 0, NULL);
            mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
            mModelIndex = (mFacing & 1) ^ 1;
            break;
        case 5:
            mPos.y = mPos.y + 0x1000;
            mBounds.InitWithBounds(this, 0, 0x8000, 0x2a000, -0x8000, ResolveWBenTopContact,
                                   (BoundsContactFn) NopWBenUndersideContact, (BoundsContactFn) ResolveWBenSideContact,
                                   0, 0, NULL);
            mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_TOP_CONTACT_FLAGS;
            mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
            mModelIndex = (mFacing & 1) ^ 1;
            break;
        case 6:
            mPos.x = mPos.x - 0x1000;
            mBounds.InitWithBounds(this, -0x2a000, 0x8000, 0, 0x2000, ResolveWBenTopContact,
                                   (BoundsContactFn) NopWBenUndersideContact, (BoundsContactFn) ResolveWBenSideContact,
                                   0, 0, NULL);
            mRotation.mAngleZ = ANGLE_QUARTER_TURN;
            mModelIndex = mFacing & 1;
            break;
        case 7:
            mPos.y = mPos.y + 0x2000;
            mBounds.InitWithBounds(this, -0x2a000, 0x8000, 0, -0x8000, ResolveWBenTopContact,
                                   (BoundsContactFn) NopWBenUndersideContact, (BoundsContactFn) ResolveWBenSideContact,
                                   0, 0, NULL);
            mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_TOP_CONTACT_FLAGS;
            mRotation.mAngleZ = ANGLE_QUARTER_TURN;
            mModelIndex = mFacing & 1;
            break;
    }
    if (mFacing == 4) {
        mCollider.SetupCollider(this, &gWBenFacing4ColliderParams, 0);
        mCollider.AddToColliderList();
    } else if (mFacing == 6) {
        mCollider.SetupCollider(this, &gWBenFacing6ColliderParams, 0);
        mCollider.AddToColliderList();
    }
    mBounds.AddToList();
    mSavedRotation.mAngleX = mRotation.mAngleX;
    mSavedRotation.mAngleY = mRotation.mAngleY;
    mSavedRotation.mAngleZ = mRotation.mAngleZ;
    mHasContact = 0;
    SetCurrentFunc(&WBen::AdvanceUntilContactThenRotate, 0);
    return TRUE;
}
