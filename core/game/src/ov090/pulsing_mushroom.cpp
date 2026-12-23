#include "ov090/pulsing_mushroom.h"
#include "fixed12.h"
#include "main/save_blocks.h"
#include "ov090/mushroom_drawers.h"
#include "types.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot_loading.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "signed_word_pair.h"
#include "background_pointer_getters.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sub_screen_animation.h"
#include "ov000/collider.h"
#include "main/emitter_managers.h"
#include "main/sound_requests.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math_3.h"
#include "neighbor_slope_rules.h"
#include "main/frame_counter.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/textured_strip.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov090/common.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

ProcessKindRecord gPulsingMushroomRecord = {{CreatePulsingMushroom, 0xc1, 0xef}, LoadPulsingMushroomFiles};

static inline void ScaleRidersWhileNarrowing(PulsingMushroom *pulsingMushroom) {
    s64 widthScale;
    LineAttachment *rider;
    if (pulsingMushroom->mCurrentFunc == &PulsingMushroom::AdvanceNarrow) {
        s32 prevExtraWidth = pulsingMushroom->mPrevExtraWidth;
        s32 extraWidth = pulsingMushroom->mExtraWidth;
        if (prevExtraWidth > -0x1000 && prevExtraWidth < 0x1000) {
            widthScale = extraWidth << 20;
        } else {
            widthScale = FX_InvFx64c(extraWidth, prevExtraWidth);
        }
        for (rider = pulsingMushroom->mLines[2].mFirstRider; rider != NULL; rider = rider->mNextObject) {
            if (pulsingMushroom->IsOwnerReactiveObjectInSlideState(rider) != 0) {
                rider->mAttachFlags = rider->mAttachFlags | LINE_ATTACHMENT_FLAG_X_NOT_CARRIED;
            } else {
                s32 shiftedDistance = rider->mLineDistance - pulsingMushroom->mPrevExtraWidth / 2 - 0x19509;
                s32 newDistance = (((s64) widthScale * shiftedDistance + 0x80000000LL) >> 32);
                newDistance += pulsingMushroom->mExtraWidth / 2;
                newDistance += 0x19509;
                if (newDistance < 0) {
                    newDistance = 0;
                }
                rider->mLineDistance = newDistance;
            }
        }
        for (rider = pulsingMushroom->mLines[0].mFirstRider; rider != NULL; rider = rider->mNextObject) {
            if (pulsingMushroom->IsOwnerReactiveObjectInSlideState(rider) != 0) {
                rider->mAttachFlags = rider->mAttachFlags | LINE_ATTACHMENT_FLAG_X_NOT_CARRIED;
            } else {
                s32 shiftedDistance = rider->mLineDistance - pulsingMushroom->mPrevExtraWidth / 2 - 0xe000;
                s32 newDistance = (((s64) widthScale * shiftedDistance + 0x80000000LL) >> 32);
                newDistance += pulsingMushroom->mExtraWidth / 2;
                newDistance += 0xe000;
                rider->mLineDistance = newDistance;
            }
        }
        for (rider = pulsingMushroom->mLines[1].mFirstRider; rider != NULL; rider = rider->mNextObject) {
            if (pulsingMushroom->IsOwnerReactiveObjectInSlideState(rider) != 0) {
                rider->mAttachFlags = rider->mAttachFlags | LINE_ATTACHMENT_FLAG_X_NOT_CARRIED;
            } else {
                s32 shiftedDistance = rider->mLineDistance + pulsingMushroom->mPrevExtraWidth / 2 + 0xe000;
                s32 newDistance = (s32) ((widthScale * shiftedDistance + 0x80000000LL) >> 32) -
                                  pulsingMushroom->mExtraWidth / 2 - 0xe000;
                if (newDistance > 0xb509) {
                    newDistance = 0xb509;
                }
                rider->mLineDistance = newDistance;
            }
        }
    } else {
        widthScale = FX_InvFx64c(pulsingMushroom->mExtraWidth + 0x32a12, pulsingMushroom->mPrevExtraWidth + 0x32a12);
        for (rider = pulsingMushroom->mLines[2].mFirstRider; rider != NULL; rider = rider->mNextObject) {
            if (pulsingMushroom->IsOwnerReactiveObjectInSlideState(rider) != 0) {
                rider->mAttachFlags = rider->mAttachFlags | LINE_ATTACHMENT_FLAG_X_NOT_CARRIED;
            } else {
                s32 newDistance = (((s64) widthScale * rider->mLineDistance + 0x80000000LL) >> 32);
                if (newDistance < 0) {
                    newDistance = 0;
                }
                rider->mLineDistance = newDistance;
            }
        }
        for (rider = pulsingMushroom->mLines[0].mFirstRider; rider != NULL; rider = rider->mNextObject) {
            if (pulsingMushroom->IsOwnerReactiveObjectInSlideState(rider) != 0) {
                rider->mAttachFlags = rider->mAttachFlags | LINE_ATTACHMENT_FLAG_X_NOT_CARRIED;
            } else {
                s32 shiftedDistance = rider->mLineDistance + 0xb509;
                rider->mLineDistance = (s32) ((widthScale * shiftedDistance + 0x80000000LL) >> 32) - 0xb509;
            }
        }
        s32 distanceOffset = 0xb509;
        for (rider = pulsingMushroom->mLines[1].mFirstRider; rider != NULL; rider = rider->mNextObject) {
            if (pulsingMushroom->IsOwnerReactiveObjectInSlideState(rider) != 0) {
                rider->mAttachFlags = rider->mAttachFlags | LINE_ATTACHMENT_FLAG_X_NOT_CARRIED;
            } else {
                s32 shiftedDistance = rider->mLineDistance + distanceOffset;
                shiftedDistance += pulsingMushroom->mPrevExtraWidth;
                shiftedDistance += 0x1c000;
                s32 newDistance = (((s64) widthScale * shiftedDistance + 0x80000000LL) >> 32);
                newDistance -= distanceOffset;
                newDistance -= pulsingMushroom->mExtraWidth;
                newDistance -= 0x1c000;
                if (newDistance > distanceOffset) {
                    newDistance = distanceOffset;
                }
                rider->mLineDistance = newDistance;
            }
        }
    }
}

static inline s32 ComputeHalfExtraWidthOffset(const s32 &extraWidth) {
    return (extraWidth >> 1) + 0xe000;
}

Process *CreatePulsingMushroom(void) {
    return new PulsingMushroom;
}

BOOL LoadPulsingMushroomFiles(void) {
    LoadPulsingMushroomDrawerFiles();
    return ResetNextZIndex();
}

BOOL PulsingMushroom::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateTextures();
}

BOOL PulsingMushroom::SetCurrentFunc(PulsingMushroomFn newFunc, s32 funcArg) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(BOOL(PulsingMushroom::*)(s32)) mCurrentFunc)(funcArg);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(BOOL(PulsingMushroom::*)(s32)) mCurrentFunc)(funcArg);
    }
    return TRUE;
}

void PulsingMushroom::AdvanceCurrentFunc(s32 funcArg) {
    (this->*(BOOL(PulsingMushroom::*)(s32)) mCurrentFunc)(funcArg);
}

s32 PulsingMushroom::ComputeExtraWidthAndSetCapThickness(u16 widthAngle) {
    s16 cosine = FX_CosIdx(widthAngle);
    s32 extraWidthAmplitude = mExtraWidthAmplitude;
    s32 extraWidth = MUL_FIXED12_ROUNDED(extraWidthAmplitude, -cosine);
    extraWidth += extraWidthAmplitude;
    mDrawer.SetCapThickness(MUL_FIXED12_ROUNDED(mCapThicknessAmplitude, cosine) + 0x18000);
    return extraWidth;
}

static inline BOOL AreValuesEqual(s32 firstValue, s32 secondValue) {
    if (firstValue == secondValue) {
        return TRUE;
    }
    return FALSE;
}

void PulsingMushroom::RefreshLines() {
    AngleLine *lines = mLines;
    s32 extraWidth = mExtraWidth;
    s32 halfWidth = (extraWidth >> 1) + 0xe000;
    s32 negatedHalfWidth = -halfWidth;
    lines->SetDistancesAndLength(negatedHalfWidth, halfWidth);
    s32 height = mHeight;
    lines[1].mOffset = PlaneVector(ComputeHalfExtraWidthOffset(extraWidth), height);
    lines[2].mOffset.SetXY(negatedHalfWidth, height);
}

BOOL PulsingMushroom::IsOwnerReactiveObjectInSlideState(LineAttachment *lineAttachment) {
    ColliderObject *owner = lineAttachment->mOwner;
    if (AreValuesEqual(owner->mGroup, 2)) {
        ReactiveObject *reactiveObject = (ReactiveObject *) owner;
        return AreValuesEqual(reactiveObject->mBehaviorState, 9);
    }
    return FALSE;
}

void PulsingMushroom::RescaleRiderDistances() {
    ScaleRidersWhileNarrowing(this);
}

void PulsingMushroom::RefreshLinesAndRescaleRiders() {
    RescaleRiderDistances();
    RefreshLines();
}

BOOL PulsingMushroom::AdvanceWiden() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mWidthAngle = -ANGLE_HALF_TURN;
        mTimer = 80;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceHoldWidened, 0);
        } else {
            mWidthAngle = mWidthAngle + 712;
            if (mWidthAngle < 0) {
                mWidthAngle = -ANGLE_HALF_TURN;
            }
        }
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        RefreshLinesAndRescaleRiders();
        mDrawExtraWidth = mExtraWidth;
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceHoldWidened() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mQuiverAngle = 0;
        mTimer = 32;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceQuiverWidened, 0);
        }
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceQuiverWidened() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        StartSoundId(SE_OBJ_YOKO_KINO_CONST, &mPos);
    } else if (funcStep == FUNC_STEP_EXIT) {
        mWidthAngle = -ANGLE_HALF_TURN;
        mTimer = 16;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceHoldAfterQuiverWidened, 0);
        } else {
            s32 quiverSine = FX_SinIdx(mQuiverAngle);
            mQuiverAngle += 0x800;
            mDrawExtraWidth = ComputeExtraWidthAndSetCapThickness((u16) (quiverSine + (quiverSine >> 2)) + 0x8000);
        }
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceHoldAfterQuiverWidened() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mTimer = 46;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceNarrow, 0);
        }
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceNarrow() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mWidthAngle = 0;
        mTimer = 80;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceHoldNarrowed, 0);
        } else {
            mWidthAngle = mWidthAngle + 712;
            if (mWidthAngle >= 0) {
                mWidthAngle = 0;
            }
        }
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        RefreshLinesAndRescaleRiders();
        mDrawExtraWidth = mExtraWidth;
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceHoldNarrowed() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mQuiverAngle = 0;
        mTimer = 32;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceQuiverNarrowed, 0);
        }
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceQuiverNarrowed() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        StartSoundId(SE_OBJ_YOKO_KINO_EXPAND, &mPos);
    } else if (funcStep == FUNC_STEP_EXIT) {
        mWidthAngle = 0;
        mTimer = 16;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceHoldAfterQuiverNarrowed, 0);
        } else {
            s32 quiverSine = FX_SinIdx(mQuiverAngle);
            mQuiverAngle += 0x800;
            mDrawExtraWidth = ComputeExtraWidthAndSetCapThickness(quiverSine + (quiverSine >> 2));
        }
    }
    return TRUE;
}

BOOL PulsingMushroom::AdvanceHoldAfterQuiverNarrowed() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep == FUNC_STEP_EXIT) {
        mTimer = 46;
    } else {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&PulsingMushroom::AdvanceWiden, 0);
        }
    }
    return TRUE;
}

void PulsingMushroom::EnterStateByCyclePosition() {
    s32 quiverSine;
    s32 counterValue = gCourseFrames;
    if ((mCreationParam & 0x10) != 0) {
        counterValue = counterValue + 174;
    }
    u32 cyclePosition = FX_ModS32(counterValue & 0x7fffffff, 348);
    if (cyclePosition < 80) {
        mWidthAngle = 0;
        mTimer = 80 - cyclePosition;
        SetCurrentFunc(&PulsingMushroom::AdvanceHoldNarrowed, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = mExtraWidth;
        return;
    }
    if (cyclePosition < 112) {
        mWidthAngle = 0;
        mQuiverAngle = (cyclePosition - 80) << 11;
        quiverSine = FX_SinIdx(mQuiverAngle);
        quiverSine += quiverSine >> 2;
        mTimer = 112 - cyclePosition;
        SetCurrentFunc(&PulsingMushroom::AdvanceQuiverNarrowed, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = ComputeExtraWidthAndSetCapThickness(quiverSine);
        return;
    }
    if (cyclePosition < 128) {
        mWidthAngle = 0;
        mTimer = 128 - cyclePosition;
        SetCurrentFunc(&PulsingMushroom::AdvanceHoldAfterQuiverNarrowed, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = mExtraWidth;
        return;
    }
    if (cyclePosition < 174) {
        mWidthAngle = (cyclePosition - 128) * 712;
        mTimer = 174 - cyclePosition;
        SetCurrentFunc(&PulsingMushroom::AdvanceWiden, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = mExtraWidth;
        return;
    }
    if (cyclePosition < 254) {
        mWidthAngle = -ANGLE_HALF_TURN;
        mTimer = 254 - cyclePosition;
        SetCurrentFunc(&PulsingMushroom::AdvanceHoldWidened, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = mExtraWidth;
        return;
    }
    if (cyclePosition < 286) {
        mWidthAngle = -ANGLE_HALF_TURN;
        mQuiverAngle = (cyclePosition - 254) << 11;
        quiverSine = FX_SinIdx(mQuiverAngle);
        mTimer = 286 - cyclePosition;
        quiverSine += quiverSine >> 2;
        SetCurrentFunc(&PulsingMushroom::AdvanceQuiverWidened, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = ComputeExtraWidthAndSetCapThickness((u16) quiverSine + 0x8000);
        return;
    }
    if (cyclePosition < 302) {
        mWidthAngle = -ANGLE_HALF_TURN;
        mTimer = 302 - cyclePosition;
        SetCurrentFunc(&PulsingMushroom::AdvanceHoldAfterQuiverWidened, 0);
        mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
        mDrawExtraWidth = mExtraWidth;
        return;
    }
    mWidthAngle = (cyclePosition - 302) * 712 - 0x8000;
    mTimer = 348 - cyclePosition;
    SetCurrentFunc(&PulsingMushroom::AdvanceNarrow, 0);
    mExtraWidth = ComputeExtraWidthAndSetCapThickness(mWidthAngle);
    mDrawExtraWidth = mExtraWidth;
}

const s32 gExtraWidthAmplitudes[] = {0x40000, 0x18000};

s32 PulsingMushroom::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    u32 creationValue = mCreationParam;
    s32 height = (creationValue & 7) + 2;
    height = height << 16;
    mUnk_6d8.x = mPos.x;
    mUnk_6d8.y = mPos.y;
    mUnk_6d8.z = mPos.z;
    mPos.y = mPos.y - height;
    mCapThicknessAmplitude = 0x8000;
    mDrawer.InitSizes(&mPos, height, 0x20000);
    mExtraWidthAmplitude = gExtraWidthAmplitudes[(creationValue & 0x100) >> 8];
    AngleLine *lines = mLines;
    mHeight = height;
    lines[0].SetupFromArgs(this, 0, 0, height, 0, 0, 0, 0, NULL);
    lines[0].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[0].mLineFlags = POINT_LINE_FLAG_START_BLOCKED | POINT_LINE_FLAG_END_BLOCKED;
    lines[0].mLineFlags = lines[0].mLineFlags | 0xc00;
    lines[1].SetupFromArgs(this, 0, 0, 0, 0xb509, 0, -0x2000, 0, NULL);
    lines[1].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[1].mLineFlags = POINT_LINE_FLAG_START_BLOCKED;
    lines[1].mLineFlags = lines[1].mLineFlags | 0x800;
    lines[2].SetupFromArgs(this, 0, 0, 0, 0, -0xb509, 0x2000, 0, NULL);
    lines[2].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[2].mLineFlags = POINT_LINE_FLAG_END_BLOCKED;
    lines[2].mLineFlags = lines[2].mLineFlags | 0x400;
    AngleLine *lineSet = mLines;
    lineSet[0].AddToList();
    lineSet[1].AddToList();
    lineSet[2].AddToList();
    mExtraWidth = 0;
    mDrawExtraWidth = 0;
    mWidthAngle = 0;
    mQuiverAngle = 0;
    mTimer = 0;
    EnterStateByCyclePosition();
    RefreshLinesAndRescaleRiders();
    mPrevExtraWidth = mExtraWidth;
    return TRUE;
}

BOOL PulsingMushroom::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    mPrevExtraWidth = mExtraWidth;
    AngleLine *lines = mLines;
    lines[0].RefreshPointsFromOwner();
    lines[1].RefreshPointsFromOwner();
    lines[2].RefreshPointsFromOwner();
    return TRUE;
}

s32 PulsingMushroom::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mDrawer.DrawWithExtraWidth(mDrawExtraWidth);
    return TRUE;
}

s32 PulsingMushroom::Release() {
    AngleLine *lines = mLines;
    lines[0].RemoveFromList();
    lines[1].RemoveFromList();
    lines[2].RemoveFromList();
    return TRUE;
}
