#include "ov097/pendulum_platform.h"
#include "ov097/height_bump_surface.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "registers.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "ov097/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/slot_input.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "timing.h"
#include "func_step.h"

inline StraightLine::StraightLine() {}

Process *CreatePendulumPlatform(void) {
    return new PendulumPlatform();
}

BOOL LoadWNegiNsbmdAndWBouNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_NEGI_NSBMD, 0);
    LoadWBouNsbtx();
    return TRUE;
}

BOOL PendulumPlatform::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_W_NEGI_NSBMD);
    if (mWNegiNsbmd.InitModelRenderObject(modelFileData, 0, 0) == 0) {
        return FALSE;
    }
    return mWBouDrawer.TryLocateWBouTexture();
}

void PendulumPlatform::SetRenderObjectUser(void *userPtr) {
    mWNegiNsbmd.mRenderObject.mPtrUser = userPtr;
}

void WriteWNegiNodeRotation(NNSG3dRS *sbcContext) {
    PendulumPlatform *user = (PendulumPlatform *) sbcContext->mRenderObj->mPtrUser;
    if (sbcContext->mC[1] != 2) {
        return;
    }
    sbcContext->mJntAnmResult->mFlag = sbcContext->mJntAnmResult->mFlag & ~2;
    WriteRotationMatrixZ(&gScratchMatrix, user->mNodeRotation.mAngleZ);
    ConcatRotationMatrixY(&gScratchMatrix, user->mNodeRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, user->mNodeRotation.mAngleX);
    CopyMatrix(gScratchMatrix.mAxes.mElements, sbcContext->mJntAnmResult->mRot.mElements);
}

void PendulumPlatform::SetRenderObjectCallback(NNSG3dSbcCallBackFunc sbcCallback) {
    mWNegiNsbmd.SetRenderObjectCallback(sbcCallback, NULL, 6, 2);
}

BOOL PendulumPlatform::SetCurrentFunc(PendulumPlatformFn newFunc, s32 funcArgument) {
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

void PendulumPlatform::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

s32 PendulumPlatform::ComputeRiderInputs(s32 *direction, s32 *directionInputCount, s32 *otherInputCount) {
    s32 riderCount = 0;
    s32 directionSum = 0;
    s32 directionCount = 0;
    s32 otherCount = 0;
    LineRider *rider = mLine.mFirstRider;
    while (rider != NULL) {
        s32 ownerSlot = (rider->mObject)->mOwnerSlot;
        if ((u32) ownerSlot < 2) {
            u16 buttonBits = gSlotDownBits[ownerSlot];
            riderCount++;
            if ((buttonBits & 0x20) != 0) {
                directionCount++;
                directionSum--;
            } else if ((buttonBits & 0x10) != 0) {
                directionCount++;
                directionSum++;
            } else if ((buttonBits & 0x40) != 0 || (buttonBits & 0x80) != 0) {
                otherCount++;
            }
        }
        rider = rider->mNext;
    }
    *direction = directionSum;
    *directionInputCount = directionCount;
    *otherInputCount = otherCount;
    return riderCount;
}

void PendulumPlatform::UpdateAngleFromPhase() {
    u16 phase = mPhase;
    s32 amplitude = mAmplitude;
    s32 sineValue = FX_SinIdx(phase);
    mRotation.mAngleZ = (s32) ((u32) sineValue * amplitude) >> 12;
}

void PendulumPlatform::UpdateAmplitude(s32 inputValue, s32 otherInputCount) {
    s32 phase = mPhase;
    s32 sineValue = FX_SinIdx(phase & 0x7fff);
    s32 amplitudeStep = 0x1000 - sineValue;
    if (otherInputCount != 0) {
        inputValue = 2;
    } else if (inputValue != 0) {
        s32 shiftedPhase = (s16) (phase + 0x4000);
        if ((shiftedPhase ^ inputValue) < 0) {
            inputValue = 2;
        } else {
            inputValue = 1;
        }
    } else {
        inputValue = 0;
    }
    switch (inputValue) {
        case 0:
            amplitudeStep = amplitudeStep * mDecayGain >> 12;
            break;

        case 1:
            amplitudeStep = amplitudeStep * mPushGain >> 12;
            break;

        default:
            amplitudeStep = amplitudeStep * mOpposedPushGain >> 12;
            break;
    }

    u32 amplitude = mAmplitude;
    amplitudeStep = amplitude + amplitudeStep;
    if (amplitudeStep < 0) {
        amplitudeStep = 0;
    } else if (amplitudeStep > 0x3fff) {
        amplitudeStep = 0x3fff;
    }
    mAmplitude = amplitudeStep;
}

BOOL PendulumPlatform::AdvanceRiderDriven(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mPhase = 0;
        mUnk_594 = mPhase;
        mRotation.mAngleZ = 0;
    } else if (step != FUNC_STEP_EXIT) {
        s32 direction;
        s32 directionInputCount;
        s32 otherInputCount;
        s32 riderCount = ComputeRiderInputs(&direction, &directionInputCount, &otherInputCount);
        if (riderCount != 0 && mRiderCount == 0) {
            s32 angleZ = mRotation.mAngleZ;
            s32 riderSpeedProduct = mLine.mRiderMoveSpeed * FX_CosIdx((u16) angleZ);
            if (angleZ < 0) {
                s32 amplitudeAdjust = riderSpeedProduct >> 14;
                if (amplitudeAdjust < 0) {
                    u32 negatedAngle = -angleZ;
                    mAmplitude = negatedAngle - amplitudeAdjust;
                    mPhase = ComputeAngleFromSineRatio(angleZ, mAmplitude);
                    mPhase = 0x8000 - mPhase;
                } else {
                    u32 negatedAngle = -angleZ;
                    mAmplitude = negatedAngle + amplitudeAdjust;
                    mPhase = ComputeAngleFromSineRatio(angleZ, mAmplitude);
                }
            } else {
                s32 amplitudeAdjust = riderSpeedProduct >> 14;
                if (amplitudeAdjust < 0) {
                    mAmplitude = angleZ - amplitudeAdjust;
                    mPhase = ComputeAngleFromSineRatio(angleZ, mAmplitude);
                    mPhase = 0x8000 - mPhase;
                } else {
                    mAmplitude = angleZ + amplitudeAdjust;
                    mPhase = ComputeAngleFromSineRatio(angleZ, mAmplitude);
                }
            }
        }
        s32 amplitude = mAmplitude;
        if (amplitude < 0) {
            mAmplitude = 0;
        } else if (amplitude > 0x3fff) {
            mAmplitude = 0x3fff;
        }
        s16 newPhase = mPhase + mPhasePerCall;
        mPhase = newPhase;
        UpdateAngleFromPhase();
        UpdateAmplitude(direction, otherInputCount);
        if (mAmplitude <= 0) {
            if (direction < 0) {
                newPhase = -0x8000;
            } else {
                newPhase = 0;
            }
            mPhase = newPhase;
        }
        mRiderCount = riderCount;
        mUnk_594 = newPhase;
    }
    return TRUE;
}

s32 PendulumPlatform::TryInitOnCreate() {
    s32 lengthUnits;
    s32 lengthFixed;
    s32 totalLength;
    u32 useTileFollower;
    u32 creationValue;
    if (!TryCreateFittedHeap(0x40, gProcessHeap)) {
        return FALSE;
    }
    mPendingReactions = 1;
    mEndBoundsSize.mX = 0x400;
    mEndBoundsSize.mY = 0x400;
    mViewBoundsSize.mX = 0x100;
    mViewBoundsSize.mY = 0xa0;
    mRiderCount = 0;
    mAmplitude = 0;
    creationValue = mCreationParam;
    lengthUnits = (creationValue & 7) + 4;
    lengthFixed = lengthUnits << 12;
    mPhasePerCall = (creationValue & 7) * 0xffe0 + 0x200;
    mPushGain = FX_Div(0x200000, lengthFixed) >> 12;
    mOpposedPushGain = FX_Div(-0x800000, lengthFixed) >> 12;
    mDecayGain = FX_Div(-0x200000, lengthFixed) >> 12;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0x100000;
    totalLength = lengthUnits << 16;
    mUnk_58c = totalLength;
    mLine.SetupLine(this, 0, 0, 0xd000, -0x8000 - totalLength, 0, 0, &mScale, 1, 1);
    mLine.AddToList();
    useTileFollower = (creationValue & 0x10) >> 4;
    mUseTileFollower = useTileFollower;
    if (useTileFollower != 0) {
        s32 followerSpeed = gPendulumPlatformFollowerSpeed[(creationValue & 0x100) >> 8];
        PlaneVector followerPos(mPos.x, mPos.y);
        mTileFollower.InitAtPosWithSpeed(&followerPos, followerSpeed, 0);
        mTileFollower.StartOnLeftTileOrFall();
    }
    SetRenderObjectCallback(WriteWNegiNodeRotation);
    SetRenderObjectUser(this);
    mNodeRotation.mAngleX = 0;
    mNodeRotation.mAngleY = 0;
    mNodeRotation.mAngleZ = 0;
    mWBouDrawer.SetupWithLength(totalLength - 0x8000);
    if (useTileFollower == 0) {
        mNodeAnglePerCall = 0x400;
    } else {
        mNodeAnglePerCall = gPendulumPlatformNodeAnglePerCall[(creationValue & 0x100) >> 8];
    }
    mTimer = 0;
    mCurrentFunc = 0;
    SetCurrentFunc(&PendulumPlatform::AdvanceRiderDriven, 0);
    return TRUE;
}

BOOL PendulumPlatform::AdvanceNormalState() {
    if (mLine.mFirstRider == NULL) {
        if (RequestEndIfOutOfBounds(0)) {
            return TRUE;
        }
    }
    if (mUseTileFollower != 0) {
        mTileFollower.AdvanceUnlessStopped();
        PlaneVector followerPos = mTileFollower.GetPos();
        mPos.x = followerPos.mX;
        mPos.y = followerPos.mY;
    }
    AdvanceCurrentFunc(0);
    s32 nodeAnglePerCall = mNodeAnglePerCall;
    if (mUseTileFollower != 0 && (mTileFollower.mBlockedFlags & 1) != 0) {
        mTileFollower.mBlockedFlags &= ~1;
        mTileFollower.mStopped = 1;
        nodeAnglePerCall = (s16) -nodeAnglePerCall;
        mNodeAnglePerCall = nodeAnglePerCall;
        mTimer = 8;
    }
    if (mTimer == 0) {
        mNodeRotation.mAngleZ = mNodeRotation.mAngleZ + nodeAnglePerCall;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            mTileFollower.mStopped = 0;
        }
    }
    mLine.mUnk_1e = mPhase;
    mLine.SetAngleAndStoreChange(mRotation.mAngleZ);
    mLine.UpdateLine();
    return TRUE;
}

s32 PendulumPlatform::DrawObject() {
    {
        Vector wNegiPos(mPos);
        wNegiPos.x = wNegiPos.x & -0x1000;
        wNegiPos.y = wNegiPos.y & -0x1000;
        wNegiPos.z = wNegiPos.z + 0x400;
        WriteTranslationMatrix(&gScratchMatrix, wNegiPos.x, wNegiPos.y, wNegiPos.z);
    }
    mWNegiNsbmd.mDrawMatrix = gScratchMatrix;
    mWNegiNsbmd.DrawWithScale(&mScale);
    Vector wBouPos(mPos);
    wBouPos.x = wBouPos.x & -0x1000;
    wBouPos.y = wBouPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mWBouDrawer.DrawAtAngle(&wBouPos, mRotation.mAngleZ);
    return TRUE;
}

s32 PendulumPlatform::Release() {
    mLine.RemoveFromList();
    return TRUE;
}

const s16 gPendulumPlatformNodeAnglePerCall[2] = {-0x400, 0x400};
const s32 gPendulumPlatformFollowerSpeed[2] = {0x800, -0x800};
ProcessKindRecord gPendulumPlatformRecord = {{CreatePendulumPlatform, 0xb8, 0xdf}, LoadWNegiNsbmdAndWBouNsbtx};
