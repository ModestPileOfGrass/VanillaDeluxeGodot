#include "ov118/savage_lift.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/sub_screen_animation.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/smoothed_value.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "neighbor_slope_rules.h"
#include "autoload_2/process_create_delete.h"
#include "ov118/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "main/slot_players.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gSavageLiftRecord = {{CreateSavageLift, 0xd7, 0x107}, LoadSavageLiftNsbmd};

const SequenceTableEntry gSequenceTable[14] = {{1, 0},          {5, 0},        {2, 0x80008},  {4, 0}, {2, 0x80008},
                                               {3, 8},          {6, 8},        {2, 0x100010}, {4, 0}, {2, 0x10480018},
                                               {4, 0x10000000}, {2, 0x400040}, {4, 0},        {0, 0}};

Process *CreateSavageLift(void) {
    return new SavageLift;
}

void SavageLift::AdvanceSequence() {
    static SavageLiftFn kindHandlers[7] = {&SavageLift::AdvanceStopped,
                                           &SavageLift::AdvanceUntilRidden,
                                           &SavageLift::AdvanceVelocityUntilDistance,
                                           &SavageLift::AdvanceTiltWithSineHeight,
                                           &SavageLift::AdvanceVelocityToZeroThenSineWave,
                                           &SavageLift::AdvanceLowerThenRise,
                                           &SavageLift::AdvanceWaitTimer};
    mSequenceTableIndex = mSequenceTableIndex + 1;
    SetCurrentFunc(kindHandlers[gSequenceTable[mSequenceTableIndex].mKind],
                   gSequenceTable[mSequenceTableIndex].mFuncArgument);
}

void SavageLift::SetCurrentFunc(SavageLiftFn newFunc, s32 argument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(argument);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_ENTER;
            (this->*mCurrentFunc)(argument);
        }
    }
}

BOOL SavageLift::IsRiddenByGroupOne() {
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        ColliderObject *owner = attachment->mOwner;
        if (owner->mGroup == 1) {
            GetObjectBySlot(mCollider.mContactSlot);
            return TRUE;
        }
        attachment = attachment->mNextObject;
    }
    return FALSE;
}

BOOL SavageLift::AdvanceUntilRidden(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (IsRiddenByGroupOne() != 0) {
            StartSoundId(SE_EMY_BIG_KURIBO_WALK, &mPos);
            AdvanceSequence();
        }
    }
    return TRUE;
}

BOOL SavageLift::AdvanceLowerThenRise(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = -0x800;
        mVelocityYPerFrame = -(mVelocity.y >> 4);
        mHomeY = mPos.y;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        s32 prevVelocityY = mVelocity.y;
        mVelocity.y = prevVelocityY + mVelocityYPerFrame;
        if (((mVelocity.y ^ prevVelocityY) & 0x80000000) != 0) {
            mVelocity.y = 0;
            mVelocityYPerFrame = -mVelocityYPerFrame;
        }
        if (mPos.y >= mHomeY) {
            AdvanceSequence();
        }
    }
    return TRUE;
}

BOOL SavageLift::AdvanceVelocityToZeroThenSineWave(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mHomeY = mPos.y;
        mVelocityYPerFrame = -(mVelocity.y / 10);
        mSineAngle = 0;
        if (mVelocity.y > 0) {
            mSineAnglePerFrame = 0x200;
        } else {
            mSineAnglePerFrame = -0x200;
        }
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (step == 1) {
            s32 prevVelocityY = mVelocity.y;
            mVelocity.y = prevVelocityY + mVelocityYPerFrame;
            if (((mVelocity.y ^ prevVelocityY) & 0x80000000) != 0) {
                mVelocity.y = 0;
                mAmplitude = mPos.y - mHomeY;
                if (mAmplitude < 0) {
                    mAmplitude = -mAmplitude;
                }
                mAmplitude = mAmplitude >> 2;
                if (mAmplitude < 0x3000) {
                    mAmplitude = 0x2f00;
                }
                mAmplitudePerFrame = mAmplitude >> 7;
                mHomeY = mPos.y;
                mCurrentFuncStep = mCurrentFuncStep + 1;
            }
        } else if (step == 2) {
            mPos.y = mHomeY + MUL_FIXED12_ROUNDED(mAmplitude, FX_SinIdx(mSineAngle));
            mSineAngle = (mSineAngle + mSineAnglePerFrame) & 0xffff;
            mAmplitude = mAmplitude - mAmplitudePerFrame;
            if ((mAmplitude >> 12) < 2) {
                mWaitTimer = 0x40;
                mCurrentFuncStep = mCurrentFuncStep + 1;
            }
        } else if (step == 3) {
            mPos.y = mHomeY + MUL_FIXED12_ROUNDED(mAmplitude, FX_SinIdx(mSineAngle));
            mSineAngle = (mSineAngle + mSineAnglePerFrame) & 0xffff;
            mWaitTimer = mWaitTimer - 1;
            if (mWaitTimer < 0) {
                AdvanceSequence();
            }
        }
    }
    return TRUE;
}

BOOL SavageLift::AdvanceVelocityUntilDistance(s32 argument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = (((argument >> 16) & 0xff) << 8) & ~0xff;
        if ((argument & 0xf0000000) != 0) {
            mVelocity.y = -mVelocity.y;
            CombineLineFlags(POINT_LINE_FLAG_Y_NOT_CARRIED);
        }
        mHomeY = mPos.y;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        ClearLineFlagBits(POINT_LINE_FLAG_Y_NOT_CARRIED);
    } else {
        if (mVelocity.y > 0x2000) {
            StartSoundIdUnlessRunning(SE_OBJ_LIFT_KYUJYOSHO, &mPos);
        } else if (mVelocity.y < -0x2000) {
            StartSoundIdUnlessRunning(SE_OBJ_LIFT_KYUKOKA, &mPos);
        }
        s32 distanceLimit = (argument & 0xff) << 16;
        s32 travelled = mPos.y - mHomeY;
        if (travelled < 0) {
            travelled = -travelled;
        }
        if (travelled >= distanceLimit) {
            AdvanceSequence();
        }
    }
    return TRUE;
}

BOOL SavageLift::AdvanceTiltWithSineHeight(s32 argument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0;
        mHomeY = mPos.y;
        mSineAngle = 0;
        mTiltsRemaining = argument;
        if ((argument & 0x100) != 0) {
            mTiltAnglePerFrame = 0x100;
        } else {
            mTiltAnglePerFrame = -0x100;
        }
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mPos.y = mHomeY;
    } else {
        s32 sineValue = FX_SinIdx(mSineAngle);
        if (sineValue >= 0) {
            sineValue = -sineValue;
        }
        mPos.y = mHomeY + MUL_FIXED12_ROUNDED(sineValue, 0xa000);
        mSineAngle = (mSineAngle + 0x800) & 0xffff;
        StartSoundIdUnlessRunning(SE_OBJ_LIFT_GATAGATA, &mPos);
        mRotation.mAngleZ = mRotation.mAngleZ + mTiltAnglePerFrame;
        if (mRotation.mAngleZ <= -0x2000) {
            mRotation.mAngleZ = -ANGLE_EIGHTH_TURN;
            mTiltAnglePerFrame = -mTiltAnglePerFrame;
            mTiltsRemaining = mTiltsRemaining - 1;
        } else if (mRotation.mAngleZ >= 0x2000) {
            mRotation.mAngleZ = ANGLE_EIGHTH_TURN;
            mTiltAnglePerFrame = -mTiltAnglePerFrame;
            mTiltsRemaining = mTiltsRemaining - 1;
        } else if (mRotation.mAngleZ == 0) {
            if ((argument & 0x10000) != 0) {
                mTiltAnglePerFrame = -mTiltAnglePerFrame;
            }
            mTiltsRemaining = mTiltsRemaining - 1;
        }
        SetLineAngle(mRotation.mAngleZ);
        if (mTiltsRemaining == 0) {
            AdvanceSequence();
        }
    }
    return TRUE;
}

BOOL SavageLift::AdvanceWaitTimer(s32 waitFrames) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0;
        mWaitTimer = waitFrames;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mWaitTimer = mWaitTimer - 1;
        if (mWaitTimer < 0) {
            AdvanceSequence();
        }
    }
    return TRUE;
}

BOOL SavageLift::AdvanceStopped(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0;
        IsRiddenByGroupOne();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        IsRiddenByGroupOne();
    }
    return TRUE;
}

BOOL SavageLift::AdvanceNormalState() {
    AdvanceCurrentFuncWithArgument();
    AdvancePositionByAngle();
    mLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void SavageLift::AdvanceCurrentFuncWithArgument() {
    if (mCurrentFunc != 0) {
        s32 funcArgument = gSequenceTable[mSequenceTableIndex].mFuncArgument;
        (this->*mCurrentFunc)(funcArgument);
    }
}

BOOL LoadSavageLiftNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAVAGE_LIFT_NSBMD, 0);
    return TRUE;
}

BOOL SavageLift::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_SAVAGE_LIFT_NSBMD);
    return mSavageLiftNsbmd.InitModelRenderObject(modelFileData, 0, 0) != 0;
}

s32 SavageLift::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mPos.y = mPos.y - ((mCreationParam & 0xf) << 12);
    mHomeY = mPos.y;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    InitAngleLine();
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0xc0;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x100;
    mViewBoundsSize.mY = 0xc0;
    mSequenceTableIndex = -1;
    AdvanceSequence();
    return TRUE;
}

void SavageLift::InitAngleLine() {
    mLine.SetupFromArgs(this, 0, 0x8000, 0, 0x40000, -0x40000, 0, 0, &mScale);
    mLine.mCarryByMovement = 1;
    mLine.mLineFlags = mLine.mLineFlags & ~POINT_LINE_FLAG_Y_NOT_CARRIED;
    mLine.mLineFlags = mLine.mLineFlags | 4;
    mLine.mLineFlags = mLine.mLineFlags | 0x2000;
    mLine.AddToList();
}

void SavageLift::SetLineAngle(s32 angle) {
    mLine.mAngle = angle;
}

void SavageLift::CombineLineFlags(s32 flagBits) {
    mLine.mLineFlags = mLine.mLineFlags | flagBits;
}

void SavageLift::ClearLineFlagBits(s32 flagBits) {
    mLine.mLineFlags = mLine.mLineFlags & ~flagBits;
}

s32 SavageLift::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mSavageLiftNsbmd.mDrawMatrix = gScratchMatrix;
    mSavageLiftNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 SavageLift::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
