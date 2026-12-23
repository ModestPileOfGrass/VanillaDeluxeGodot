#include "coop.h"  // PORT: coop
#include "ov088/lift_drawer.h"
#include "fixed12.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov088/common.h"
#include "ov088/shifting_lift.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov010/tiled_part_quad_bar.h"
#include "main/remembered_game_state.h"
#include "main/smoothed_value.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/view_bounds_checks.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

const s16 gShiftFactorByRiderCount[] = {0, 0x55, 0x88, 0};
const s32 gLiftVerticalSpeeds[] = {0x400, -0x400};
const s32 gMiddleSegmentTextureIndices[] = {7, 1};

Process *CreateShiftingLift(void) {
    return new ShiftingLift();
}

BOOL LoadShiftingLiftFiles(void) {
    LoadBLiftNsbtx();
    return TRUE;
}

BOOL ShiftingLift::TryCreateModelsOrLocateTexture() {
    return TryLocateBLiftTexture(&mDrawer.mTextureHolder);
}

BOOL ShiftingLift::SetCurrentFunc(ShiftingLiftFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void ShiftingLift::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

s32 ShiftingLift::ScanRidersAndDefeatGroupTwo(s32 *offsetSum, s32 *diveFlag, s32 *contactFlags) {
    s32 riderCount = 0;
    *diveFlag = 0;
    *offsetSum = 0;
    *contactFlags = 0;
    u8 diveTimer = mDiveTimer;
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        ColliderObject *owner = attachment->mOwner;
        if (owner->mGroup == 1) {
            SlotPlayer *player = (SlotPlayer *) owner;
            *offsetSum = *offsetSum + (attachment->mLineDistance - 0x3c000);
            riderCount++;
            if (mIsMovingDown == 0) {
                if ((player->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) !=
                    0) {
                    diveTimer = 30;
                    *contactFlags = *contactFlags | 1;
                }
            }
            if ((player->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK) != 0) {
                *contactFlags = *contactFlags | 2;
            }
            if (diveTimer == 0) {
                if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                    diveTimer = 30;
                    *diveFlag = 1;
                }
            }
        } else if (owner->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
            ReactiveObject *object = (ReactiveObject *) owner;
            if (object->mMainTileContact.RefreshContactFlags(0) != 0) {
                object->mContactSide = ((attachment->mLineDistance - 0x3c000) >> 31) & 1;
                DefeatAndAddScore(object);
            }
        }
        attachment = attachment->mNextObject;
    }
    if (diveTimer != 0) {
        mDiveTimer = diveTimer - 1;
    }
    return riderCount;
}

void ShiftingLift::AdvanceRotationToward(s16 targetAngle) {
    s16 angle = mRotation.mAngleZ;
    s16 newAngle;
    if ((s16) (targetAngle - angle) < 0) {
        s16 steppedAngle = angle - 0x100;
        newAngle = steppedAngle;
        if ((s16) (targetAngle - steppedAngle) > 0) {
            newAngle = targetAngle;
        }
    } else {
        s16 steppedAngle = angle + 0x100;
        newAngle = steppedAngle;
        if ((s16) (targetAngle - steppedAngle) < 0) {
            newAngle = targetAngle;
        }
    }
    mRotation.mAngleZ = newAngle;
}

BOOL ShiftingLift::AdvanceUntilEnoughRiders(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mDrawer.mSegmentTextureIndices[0] = 4;
        switch (mMoveKind) {
            case SHIFTING_LIFT_MOVE_ADD_SPEED:
                mDrawer.mSegmentTextureIndices[3] = 8;
                break;
            case SHIFTING_LIFT_MOVE_SUBTRACT_SPEED:
                mDrawer.mSegmentTextureIndices[3] = 2;
                break;
            case SHIFTING_LIFT_MOVE_BY_MOVING_DOWN_FLAG:
                mDrawer.mSegmentTextureIndices[3] = (mIsMovingDown << 1) + 8;
                break;
        }
        mDrawer.mSegmentTextureIndices[6] = 6;
    } else if (funcStep != FUNC_STEP_EXIT) {
        s32 offsetSum;
        s32 diveFlag;
        s32 contactFlags;
        if (ScanRidersAndDefeatGroupTwo(&offsetSum, &diveFlag, &contactFlags) >= mRidersToStart) {
            SetCurrentFunc(&ShiftingLift::AdvanceMoving, 0);
        }
    }
    return TRUE;
}

BOOL ShiftingLift::AdvanceMoving(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mDrawer.mSegmentTextureIndices[0] = 3;
        switch (mMoveKind) {
            case SHIFTING_LIFT_MOVE_ADD_SPEED:
                mDrawer.mSegmentTextureIndices[3] = 7;
                break;
            case SHIFTING_LIFT_MOVE_SUBTRACT_SPEED:
                mDrawer.mSegmentTextureIndices[3] = 1;
                break;
            case SHIFTING_LIFT_MOVE_BY_MOVING_DOWN_FLAG:
                mDrawer.mSegmentTextureIndices[3] = (mIsMovingDown << 1) + 7;
                break;
        }
        mDrawer.mSegmentTextureIndices[6] = 5;
    } else if (funcStep != FUNC_STEP_EXIT) {
        s32 offsetSum;
        s32 diveFlag;
        s32 contactFlags;
        s32 riderCount = ScanRidersAndDefeatGroupTwo(&offsetSum, &diveFlag, &contactFlags);
        if (offsetSum < 0) {
            mDrawer.mSegmentTextureIndices[0] = 3;
            mDrawer.mSegmentTextureIndices[6] = 6;
        } else if (offsetSum > 0) {
            mDrawer.mSegmentTextureIndices[0] = 4;
            mDrawer.mSegmentTextureIndices[6] = 5;
        } else {
            mDrawer.mSegmentTextureIndices[0] = 4;
            mDrawer.mSegmentTextureIndices[6] = 6;
        }
        switch (mLifetimeKind) {
            case SHIFTING_LIFT_LIFETIME_COUNT_DOWN:
                mLifetimeRemaining = mLifetimeRemaining - 1;
                break;
            case SHIFTING_LIFT_LIFETIME_RESET_ONE_RIDER:
            case SHIFTING_LIFT_LIFETIME_RESET_ALL_RIDERS:
                if (riderCount < mRidersToKeep) {
                    mLifetimeRemaining = mLifetimeRemaining - 1;
                } else {
                    mLifetimeRemaining = mLifetimeFrameCount;
                }
                break;
        }
        s32 shift;
        if ((contactFlags & 2) != 0) {
            shift = 0;
        } else {
            shift = MUL_FIXED12_ROUNDED(offsetSum, gShiftFactorByRiderCount[riderCount]);
            if (shift < -0x4000) {
                shift = -0x4000;
            } else if (shift > 0x4000) {
                shift = 0x4000;
            }
        }
        mPos.x = mPos.x + shift;
        switch (mMoveKind) {
            case SHIFTING_LIFT_MOVE_ADD_SPEED:
                mPos.y = mPos.y + 0x400;
                break;
            case SHIFTING_LIFT_MOVE_SUBTRACT_SPEED:
                mPos.y = mPos.y - 0x400;
                break;
            case SHIFTING_LIFT_MOVE_BY_MOVING_DOWN_FLAG:
                if ((contactFlags & 1) != 0) {
                    mIsMovingDown = 1;
                    mMovingDownTimer = 0x78;
                } else if (diveFlag != 0) {
                    if (mIsMovingDown != 0) {
                        mIsMovingDown = 0;
                        mMovingDownTimer = 0;
                    }
                }
                if (mMovingDownTimer != 0) {
                    mMovingDownTimer = mMovingDownTimer - 1;
                    if (mMovingDownTimer == 0) {
                        mIsMovingDown = 0;
                    }
                }
                mDrawer.mSegmentTextureIndices[3] = gMiddleSegmentTextureIndices[mIsMovingDown & 1];
                mPos.y = mPos.y + gLiftVerticalSpeeds[mIsMovingDown];
                break;
        }
        if ((contactFlags & 2) == 0) {
            AdvanceRotationToward(-shift >> 2);
        }
        RectRecord *rect = FindRectById(mContainingRectId, NULL);
        s32 topLimit = -(rect->mTop << 12);
        topLimit = topLimit - 0x80000;
        if (mPos.y >= topLimit) {
            mPos.y = topLimit;
            SetCurrentFunc(&ShiftingLift::AdvanceStopped, 0);
        }
    }
    return TRUE;
}

BOOL ShiftingLift::AdvanceStopped(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mDrawer.mSegmentTextureIndices[0] = 4;
        switch (mMoveKind) {
            case SHIFTING_LIFT_MOVE_ADD_SPEED:
                mDrawer.mSegmentTextureIndices[3] = 8;
                break;
            case SHIFTING_LIFT_MOVE_SUBTRACT_SPEED:
                mDrawer.mSegmentTextureIndices[3] = 2;
                break;
            case SHIFTING_LIFT_MOVE_BY_MOVING_DOWN_FLAG:
                mDrawer.mSegmentTextureIndices[3] = (mIsMovingDown << 1) + 8;
                break;
        }
        mDrawer.mSegmentTextureIndices[6] = 6;
    } else if (funcStep != FUNC_STEP_EXIT) {
        AdvanceRotationToward(0);
    }
    return TRUE;
}

ProcessKindRecord gShiftingLiftRecord = {{CreateShiftingLift, 0xc6, 0xf5}, LoadShiftingLiftFiles};

s32 ShiftingLift::TryInitOnCreate() {
    mKeepsLineOnRelease = 0;
    mLine.SetupFromArgs(this, 0, 0, 0x8000, 0x3c000, -0x3c000, 0, 0, NULL);
    u32 startKind;
    u32 creationValue = mCreationParam;
    if ((creationValue & 0x100000) != 0 && gIsRememberedGameStateSet == 0) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mEndBoundsSize.mX = 0x70;
    mEndBoundsSize.mY = 0x10;
    mViewBoundsSize.mX = 0x70;
    mViewBoundsSize.mY = 0x10;
    mRotation.mAngleZ = 0;
    mDrawer.InitSegments();
    mLine.AddToList();
    mMoveKind = creationValue & 3;
    mIsMovingDown = 0;
    startKind = (creationValue & 0x30) >> 4;
    switch (startKind) {
        case 0:
            mRidersToStart = 1;
            break;
        case 1:
            mRidersToStart = coop_rules_slots();
            break;
    }
    mKeepsLineOnRelease = creationValue & 0x100;
    mUnk_4d1 = 0;
    u32 lifetimeKind = (creationValue & 0x3000) >> 12;
    mLifetimeKind = lifetimeKind;
    switch (lifetimeKind) {
        case SHIFTING_LIFT_LIFETIME_RESET_ONE_RIDER:
            mRidersToKeep = 1;
            break;
        case SHIFTING_LIFT_LIFETIME_RESET_ALL_RIDERS:
            mRidersToKeep = coop_rules_slots();
            break;
    }
    u32 lifetimeMultiplier = (creationValue & 0xf0000) >> 16;
    if (lifetimeMultiplier == 0) {
        lifetimeMultiplier = 5;
    }
    mLifetimeFrameCount = (lifetimeMultiplier << 6);
    mLifetimeRemaining = (lifetimeMultiplier << 6);
    mDiveTimer = 0;
    mMovingDownTimer = 0;
    mCurrentFunc = 0;
    if (startKind == 2) {
        SetCurrentFunc(&ShiftingLift::AdvanceMoving, 0);
    } else {
        SetCurrentFunc(&ShiftingLift::AdvanceUntilEnoughRiders, 0);
    }
    return TRUE;
}

BOOL ShiftingLift::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    if (mLifetimeKind != 0 && mLifetimeRemaining <= 0) {
        RequestEnd();
        if (mEntryFlagsPointer != NULL) {
            *mEntryFlagsPointer = 0;
        }
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    mLine.mAngle = mRotation.mAngleZ;
    mLine.RefreshPointsFromOwner();
    return TRUE;
}

s32 ShiftingLift::DrawObject() {
    if (mLifetimeKind != 0 && mLifetimeRemaining < 0x80 && ((mLifetimeRemaining >> 2) & 1) != 0) {
        return TRUE;
    }
    Vector drawPos = mPos;
    Rotation rotation = mRotation;
    CallWrapPositionFunc(&drawPos, &rotation, 1);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    {
        Vector roundedPos(drawPos.x & -0x1000, drawPos.y & -0x1000, drawPos.z);
        mDrawer.DrawSegments(&roundedPos, rotation.mAngleZ);
    }
    if (gWrapLevel == 1) {
        if ((drawPos.x >> 19) != 0) {
            drawPos.x = drawPos.x - 0x100000;
        } else {
            drawPos.x = drawPos.x + 0x100000;
        }
        G3_LoadMtx43(&gViewMatrix);
        Vector wrappedPos(drawPos.x & -0x1000, drawPos.y & -0x1000, drawPos.z);
        mDrawer.DrawSegments(&wrappedPos, rotation.mAngleZ);
    }
    return TRUE;
}

s32 ShiftingLift::Release() {
    if (mKeepsLineOnRelease != 0) {
        mUnk_4d1 = 1;
        return FALSE;
    }
    mLine.RemoveFromList();
    return TRUE;
}

void DefeatAndAddScore(ReactiveObject *object) {
    Vector *posPtr = &object->mPos;
    Vector pos = *posPtr;
    Vector *centerOffsetPtr = &object->mCenterOffset;
    Vector centerOffset = *centerOffsetPtr;
    object->mDefeated = 1;
    for (s32 i = 0; i < GetSlotCount(); i++) {
        SlotPlayer *player = GetObjectBySlot(i);
        if (player != NULL && player->mLinkedObject == object) {
            TryUnlinkObject(player, object);
        }
    }
    pos += centerOffset;
    CreateEmitters121And122At(pos);
    StartSoundId(SE_EMY_KAME_KERU, &pos);
    object->RequestEndAndAdjustEntry(1);
    object->AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, gCurrentSlot);
}
