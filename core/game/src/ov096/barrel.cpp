#include "coop.h"  // PORT: coop
#include "ov096/barrel.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "main/line_attachment.h"
#include "types.h"
#include "main/plane_vector.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "geometry_flush_and_node_opcodes.h"
#include "neighbor_slope_rules.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov096/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

static const s32 data_ov096_unused[2] = {0, 0};

ProcessKindRecord gBarrelRecord = {{CreateBarrel, 0xd0, 0xff}, LoadBarrelNsbmd};

Process *CreateBarrel(void) {
    return new Barrel();
}

BOOL LoadBarrelNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BARREL_NSBMD, 0);
    return TRUE;
}

BOOL Barrel::TryCreateModelsOrLocateTexture() {
    return mBarrelNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BARREL_NSBMD), 0, 0) != 0;
}

void Barrel::SetCurrentFunc(BarrelFn newFunc, s32 funcArgument) {
    if (mCurrentFunc == newFunc) {
        return;
    }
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

BOOL Barrel::TryUpdateRiderPower() {
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        if (attachment->mOwner->mGroup == 1) {
            mRiderPower = GetObjectBySlot(mCollider.mContactSlot)->mPower;
            return TRUE;
        }
        attachment = attachment->mNextObject;
    }
    return FALSE;
}

BOOL Barrel::AdvanceFollowSurfaceState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0;
        mVelocityYPerCall = 0;
        mVelocityYDecreasePerCall = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (TryUpdateRiderPower() == 0) {
            mPos.y = mSurfaceY;
        } else {
            SetCurrentFunc(&Barrel::AdvanceLowerState, 0);
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceTinyRiderAtSurfaceState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0;
        mVelocityYPerCall = 0;
        mVelocityYDecreasePerCall = 0;
        mPos.y = mSurfaceY;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (TryUpdateRiderPower() != 0) {
            if (mRiderPower == SLOT_PLAYER_STATE_POWER_TINY) {
                if (TryUpdateRiderPower() == 0) {
                    SetCurrentFunc(&Barrel::AdvanceFollowSurfaceState, 0);
                }
            } else {
                SetCurrentFunc(&Barrel::AdvanceFollowSurfaceState, 0);
            }
        } else {
            mSecondSpinTimer = 0x14;
            SetCurrentFunc(&Barrel::AdvanceFollowSurfaceState, 0);
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceLowerState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        if (mRiderPower == SLOT_PLAYER_STATE_POWER_TINY) {
            mVelocityYPerCall = 0x200;
        } else {
            mVelocityYPerCall = 0xc0;
        }
        mVelocity.y = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mVelocityYPerCall = 0;
    } else if (TryUpdateRiderPower() != 0) {
        mVelocity.y = mVelocity.y - mVelocityYPerCall;
        s32 lowerLimit = mSurfaceY - 0x4000;
        if (mPos.y < lowerLimit) {
            if (mRiderPower == SLOT_PLAYER_STATE_POWER_TINY) {
                SetCurrentFunc(&Barrel::AdvanceRiseState, 0);
            } else {
                mPos.y = lowerLimit;
                mVelocity.y = 0;
                mVelocityYDecreasePerCall = 0x80;
                Vector surfacePos(mPos.x, gSurfaceHeights[gCurrentSlot], 0x80000);
                surfacePos.y = surfacePos.y - 0x8000;
                StartSoundId(SE_OBJ_SPRAY, &mPos);
                AddSurfaceRipple(mPos.x, 2);
                SetCurrentFunc(&Barrel::AdvanceSinkWithRiderState, 0);
            }
        }
    } else {
        if (mRiderPower == SLOT_PLAYER_STATE_POWER_TINY) {
            mSecondSpinTimer = 0x14;
        } else {
            mFirstSpinTimer = 0x14;
        }
        SetCurrentFunc(&Barrel::AdvanceRiseState, 0);
    }
    return TRUE;
}

BOOL Barrel::AdvanceRiseState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        s32 riderPower = mRiderPower;
        if (riderPower == SLOT_PLAYER_STATE_POWER_TINY) {
            mVelocityYPerCall = 0x80;
        } else if (riderPower == 0) {
            mVelocityYPerCall = 0x800;
        } else {
            mVelocityYPerCall = 0x1000;
        }
        mVelocity.y = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mVelocityYPerCall = 0;
    } else if (TryUpdateRiderPower() == 0) {
        mVelocity.y = mVelocity.y + mVelocityYPerCall;
        s32 surfaceNoRider = mSurfaceY;
        if (mPos.y > surfaceNoRider) {
            mPos.y = surfaceNoRider;
            if (mRiderPower == SLOT_PLAYER_STATE_POWER_TINY) {
                mSecondSpinTimer = 0x14;
                SetCurrentFunc(&Barrel::AdvanceTinyRiderAtSurfaceState, 0);
            } else {
                mFirstSpinTimer = 0x14;
                SetCurrentFunc(&Barrel::AdvanceFollowSurfaceState, 0);
            }
        }
    } else if (mRiderPower == SLOT_PLAYER_STATE_POWER_TINY) {
        mVelocity.y = mVelocity.y + mVelocityYPerCall;
        s32 surfaceTinyRider = mSurfaceY;
        if (mPos.y > surfaceTinyRider) {
            mPos.y = surfaceTinyRider;
            SetCurrentFunc(&Barrel::AdvanceTinyRiderAtSurfaceState, 0);
        }
    } else {
        SetCurrentFunc(&Barrel::AdvanceLowerState, 0);
    }
    return TRUE;
}

BOOL Barrel::AdvanceSinkWithRiderState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocityYDecreasePerCall = 0x100;
        mHasHalvedVelocity = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (TryUpdateRiderPower() == 0) {
            mFirstSpinTimer = 0x14;
            mVelocityYDecreasePerCall = -0x100;
            SetCurrentFunc(&Barrel::AdvanceRiseUntilSurfaceThenBob, 0);
        } else {
            s32 velocityY = mVelocity.y;
            if (velocityY >= -0x2000) {
                mVelocity.y = velocityY - mVelocityYDecreasePerCall;
            }
            s32 depthLimit;
            s32 surface = mSurfaceY;
            s32 currentY = mPos.y;
            if (currentY > surface - 0x14000 && mHasHalvedVelocity == 0) {
                mVelocity.y = mVelocity.y >> 1;
                mHasHalvedVelocity = 1;
            } else if (mVelocity.y < 0) {
                depthLimit = 0x40000;
                if (mRiderPower == SLOT_PLAYER_STATE_POWER_GIANT) {
                    depthLimit = 0x80000;
                }
                if (currentY >= surface - depthLimit) {
                    mLine.mLineFlags = mLine.mLineFlags & ~POINT_LINE_FLAG_Y_NOT_CARRIED;
                } else {
                    mLine.mLineFlags = mLine.mLineFlags | POINT_LINE_FLAG_Y_NOT_CARRIED;
                    ((SlotPlayer *) coop_near_player())->TryJumpWithSpeed(0x1000, 0, 0, 1, 0);  // PORT: coop, was GetObjectBySlot(0)
                    SetCurrentFunc(&Barrel::AdvanceTwoFramesThenSecondSpin, 0);
                }
            }
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceTwoFramesThenSecondSpin(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mStateFrames = 0;
        mHasHalvedVelocity = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y - mVelocityYDecreasePerCall;
        mStateFrames = mStateFrames + 1;
        if (mStateFrames >= 2) {
            mSecondSpinTimer = 0x14;
            mVelocityYDecreasePerCall = -0x100;
            SetCurrentFunc(&Barrel::AdvanceRiseUntilSurfaceThenBob, 0);
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceRiseUntilSurfaceThenBob(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocityYDecreasePerCall = -0x100;
        mHasHalvedVelocity = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (TryUpdateRiderPower() != 0 && mRiderPower != SLOT_PLAYER_STATE_POWER_TINY) {
            mLine.mLineFlags = mLine.mLineFlags & ~POINT_LINE_FLAG_Y_NOT_CARRIED;
            SetCurrentFunc(&Barrel::AdvanceRiseThenSinkNearSurface, 0);
        } else {
            s32 velocityY = mVelocity.y;
            if (velocityY < 0x2000) {
                mVelocity.y = velocityY - mVelocityYDecreasePerCall;
            }
            if (mPos.y > mSurfaceY) {
                SetCurrentFunc(&Barrel::AdvanceBobByImpactDepth, 0);
                Vector surfacePos(mPos.x, gSurfaceHeights[gCurrentSlot], 0x80000);
                surfacePos.y = surfacePos.y - 0x8000;
                StartSoundId(SE_OBJ_SPRAY, &mPos);
                AddSurfaceRipple(mPos.x, 2);
            }
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceRiseThenSinkNearSurface(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocityYDecreasePerCall = -0x100;
        mHasHalvedVelocity = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        s32 velocityY = mVelocity.y;
        if (velocityY < 0x2000) {
            mVelocity.y = velocityY - mVelocityYDecreasePerCall;
        }
        if (mPos.y >= mSurfaceY - 0x10000) {
            mVelocityYDecreasePerCall = 0x80;
            SetCurrentFunc(&Barrel::AdvanceSinkWithRiderState, 0);
        }
        if (mPos.y > mSurfaceY) {
            SetCurrentFunc(&Barrel::AdvanceBobByImpactDepth, 0);
            Vector surfacePos(mPos.x, gSurfaceHeights[gCurrentSlot], 0x80000);
            surfacePos.y = surfacePos.y - 0x8000;
            StartSoundId(SE_OBJ_SPRAY, &mPos);
            AddSurfaceRipple(mPos.x, 2);
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceBobByImpactDepth(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        s32 velocityY = mVelocity.y;
        if (velocityY >= 0x1800) {
            mImpactDepth = 4;
        } else if (velocityY >= 0x1000) {
            mImpactDepth = 3;
        } else if (velocityY > 0xd00) {
            mImpactDepth = 2;
        } else {
            mImpactDepth = 1;
        }
        mVelocity.y = mVelocity.y >> 2;
        mVelocityYDecreasePerCall = mVelocityYDecreasePerCall ^ -1;
        mVelocityYDecreasePerCall = mVelocityYDecreasePerCall + 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (TryUpdateRiderPower() != 0 && mRiderPower != SLOT_PLAYER_STATE_POWER_TINY) {
            SetCurrentFunc(&Barrel::AdvanceSinkWithRiderState, 0);
        } else {
            mVelocity.y = mVelocity.y - mVelocityYDecreasePerCall;
            s32 decreasePerCall = mVelocityYDecreasePerCall;
            if (decreasePerCall > 0) {
                if (mPos.y < mSurfaceY - (mImpactDepth << 12)) {
                    mVelocityYDecreasePerCall = decreasePerCall ^ -1;
                    mVelocityYDecreasePerCall = mVelocityYDecreasePerCall + 1;
                    mVelocity.y = mVelocity.y >> 1;
                    mImpactDepth = mImpactDepth >> 2;
                }
            } else if (mPos.y > mSurfaceY) {
                mVelocityYDecreasePerCall = decreasePerCall ^ -1;
                mVelocityYDecreasePerCall = mVelocityYDecreasePerCall + 1;
                mVelocity.y = mVelocity.y >> 2;
                if (mImpactDepth == 0) {
                    mPos.y = mSurfaceY;
                    SetCurrentFunc(&Barrel::AdvanceFollowSurfaceState, 0);
                }
            }
        }
    }
    return TRUE;
}

BOOL Barrel::AdvanceNormalState() {
    mSurfaceY = gSurfaceHeights[gCurrentSlot];
    (this->*mCurrentFunc)(0);
    if (mFirstSpinTimer != 0) {
        mFirstSpinTimer = mFirstSpinTimer - 1;
        mRotation.mAngleX = mRotation.mAngleX + 0x400;
        if (mFirstSpinTimer == 0) {
            mFirstSpinAnglePerCall = 0x401;
            mIsFirstSpinReturning = 0;
        }
    } else {
        s32 firstSpinAnglePerCall = mFirstSpinAnglePerCall;
        if (firstSpinAnglePerCall != 0) {
            mRotation.mAngleX = mRotation.mAngleX + firstSpinAnglePerCall;
            firstSpinAnglePerCall = mFirstSpinAnglePerCall;
            if (firstSpinAnglePerCall >= 0x200) {
                mFirstSpinAnglePerCall = firstSpinAnglePerCall - 0x30;
            } else if (mIsFirstSpinReturning == 0) {
                if (firstSpinAnglePerCall >= -0x200) {
                    mFirstSpinAnglePerCall = firstSpinAnglePerCall - 0x20;
                } else if (firstSpinAnglePerCall >= -0x400) {
                    mFirstSpinAnglePerCall = firstSpinAnglePerCall - 0x10;
                } else {
                    mIsFirstSpinReturning = 1;
                    mFirstSpinAnglePerCall = mFirstSpinAnglePerCall + 0x10;
                }
            } else {
                if (firstSpinAnglePerCall >= -0x100) {
                    mFirstSpinAnglePerCall = firstSpinAnglePerCall + 4;
                } else {
                    mFirstSpinAnglePerCall = firstSpinAnglePerCall + 8;
                }
                if (mFirstSpinAnglePerCall >= 0) {
                    mFirstSpinAnglePerCall = 0;
                }
            }
        }
    }
    if (mSecondSpinTimer != 0) {
        mSecondSpinTimer = mSecondSpinTimer - 1;
        mRotation.mAngleX = mRotation.mAngleX + 0x200;
        if (mFirstSpinTimer == 0) {
            mSecondSpinAnglePerCall = 0x301;
            mIsSecondSpinReturning = 0;
        }
    } else {
        s32 secondSpinAnglePerCall = mSecondSpinAnglePerCall;
        if (secondSpinAnglePerCall != 0) {
            mRotation.mAngleX = mRotation.mAngleX + secondSpinAnglePerCall;
            secondSpinAnglePerCall = mSecondSpinAnglePerCall;
            if (secondSpinAnglePerCall >= 0x200) {
                mSecondSpinAnglePerCall = secondSpinAnglePerCall - 0x30;
            } else if (mIsSecondSpinReturning == 0) {
                if (secondSpinAnglePerCall >= -0x100) {
                    mSecondSpinAnglePerCall = secondSpinAnglePerCall - 0x20;
                } else if (secondSpinAnglePerCall >= -0x200) {
                    mSecondSpinAnglePerCall = secondSpinAnglePerCall - 0x10;
                } else {
                    mIsSecondSpinReturning = 1;
                    mSecondSpinAnglePerCall = mSecondSpinAnglePerCall + 0x10;
                }
            } else {
                if (secondSpinAnglePerCall >= -0x100) {
                    mSecondSpinAnglePerCall = secondSpinAnglePerCall + 4;
                } else {
                    mSecondSpinAnglePerCall = secondSpinAnglePerCall + 8;
                }
                if (mSecondSpinAnglePerCall >= 0) {
                    mSecondSpinAnglePerCall = 0;
                }
            }
        }
    }
    mLine.RefreshPointsFromOwner();
    AdvancePositionByAngle();
    if (mIsEndCheckSkipped == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 Barrel::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mIsEndCheckSkipped = (mCreationParam & 1) != 0;
    mFirstSpinTimer = 0;
    mSecondSpinTimer = 0;
    mFirstSpinAnglePerCall = 0;
    mSecondSpinAnglePerCall = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleX = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = ANGLE_QUARTER_TURN;
    mPos.z = 0x60000;
    mSurfaceY = gSurfaceHeights[gCurrentSlot];
    mLine.SetupFromArgs(this, 0, 0x10000, 0x4000, 0x1c000, -0x1c000, 0, 0, NULL);
    mLine.mLineFlags = 6;
    mLine.AddToList();
    SetCurrentFunc(&Barrel::AdvanceFollowSurfaceState, 0);
    return TRUE;
}

s32 Barrel::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mBarrelNsbmd.mDrawMatrix = gScratchMatrix;
    mBarrelNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 Barrel::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
