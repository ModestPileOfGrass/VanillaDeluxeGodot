#include "ov096/kuruma_4.h"
#include "main/smoothed_value.h"
#include "ov000/reactive_object.h"
#include "main/line_attachment.h"
#include "types.h"
#include "main/plane_vector.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "main/file_slot_loading.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "ov096/common.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

ProcessKindRecord gKuruma4Record = {{CreateKuruma4, 0xb7, 0xde}, LoadKuruma4FilesAndResetNextZIndex};

Kuruma4Line::Kuruma4Line() {}

Process *CreateKuruma4(void) {
    return new Kuruma4();
}

BOOL LoadKuruma4FilesAndResetNextZIndex(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KURUMA4_NSBMD, 0);
    LoadFileById(FILE_ENEMY_KURUMA_LIFT_NSBTX);
    return ResetNextZIndex();
}

BOOL Kuruma4::TryCreateModelsOrLocateTexture() {
    if (mKuruma4Nsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_KURUMA4_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mKurumaLiftNsbtx.TryLocateTextureById(0x588);
}

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

BOOL Kuruma4::IsTileBitSetAtPos(PlaneVector *pos) {
    return (GetTileValueAtFixedPos(pos->mX, pos->mY) & 0x10000) != 0;
}

void Kuruma4::InitLines() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        entry->mLine.SetupFromArgs(this, 0, 0, 0x8000, 0x14000, -0x14000, 0, 0, NULL);
        s32 posY = mPos.y;
        s32 posX = mPos.x;
        entry->mPos.mX = posX;
        entry->mPos.mY = posY;
        entry->mPrevPos.mX = entry->mPos.mX;
        entry->mPrevPos.mY = entry->mPos.mY;
        entry->mAngle = 0;
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::RemoveLinesFromList() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        entry->mLine.RemoveFromList();
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::UpdateLinePointsFromOwner() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        entry->mLine.RefreshPointsFromOwner();
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::DrawAtEachRoundedPosition() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        Vector roundedPos;
        roundedPos.x = entry->mPos.mX;
        roundedPos.y = entry->mPos.mY;
        roundedPos.z = mPos.z;
        roundedPos.x = roundedPos.x & -0x1000;
        roundedPos.y = roundedPos.y & -0x1000;
        G3_LoadMtx43(&gViewMatrix);
        static Vector origin(-0x10000, 0x8000, 0);
        mKurumaLiftNsbtx.DrawQuadsOfLength(&roundedPos, &origin, 0x20000, 0);
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::UpdateLineOffsetsAndPositions() {
    s32 angle = (u16) mAngle;
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        s32 newAngle = (u16) angle;
        s32 tableIndex = newAngle >> 4;
        entry->mPos.mX = FX_SinCosTable_[tableIndex * 2 + 1] << 5;
        entry->mPos.mY = FX_SinCosTable_[tableIndex * 2] << 5;
        angle += 0x4000;
        entry->mLine.mOffset.mX = entry->mPos.mX;
        entry->mLine.mOffset.mY = entry->mPos.mY;
        entry->mPos.mX = entry->mPos.mX + mPos.x;
        entry->mPos.mY = entry->mPos.mY + mPos.y;
        entry->mAngle = newAngle;
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::SetPrevPositions() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        entry->mPrevPos.mX = entry->mPos.mX;
        entry->mPrevPos.mY = entry->mPos.mY;
        entry++;
    } while (entry < entriesEnd);
}

BOOL Kuruma4::TryGetRiderLineAngle(s16 *angleOut) {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        LineAttachment *attachment = entry->mLine.mFirstRider;
        while (attachment != NULL) {
            if (attachment->mOwner->mGroup == 1) {
                *angleOut = entry->mAngle;
                return TRUE;
            }
            attachment = attachment->mNextObject;
        }
        entry++;
    } while (entry < entriesEnd);
    return FALSE;
}

BOOL Kuruma4::IsAnyLineSideOnTileBit() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        PlaneVector probePos;
        probePos.mX = entry->mPos.mX;
        probePos.mY = entry->mPos.mY;
        probePos.mX = probePos.mX - 0x10000;
        if (IsTileBitSetAtPos(&probePos) != 0) {
            return TRUE;
        }
        probePos.mX = probePos.mX + 0x20000;
        if (IsTileBitSetAtPos(&probePos) != 0) {
            return TRUE;
        }
        entry++;
    } while (entry < entriesEnd);
    return FALSE;
}

void Kuruma4::AddCrossingRipplesForLines() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        s32 posZ = mPos.z;
        Vector currentPos(entry->mPos.mX, entry->mPos.mY - 0x8000, posZ);
        Vector prevPos(entry->mPrevPos.mX, entry->mPrevPos.mY - 0x8000, posZ);
        AddCrossingRippleAndEmitters(currentPos, &prevPos, 1, 1);
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::RemoveLinesFromList2() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        entry->mLine.RemoveFromList();
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::AddLinesToList() {
    Kuruma4Line *entry = mLines;
    Kuruma4Line *entriesEnd = mLines + 4;
    do {
        entry->mLine.AddToList();
        entry++;
    } while (entry < entriesEnd);
}

void Kuruma4::NopDraw() {}

void Kuruma4::FlushBufferAndDrawWithModel() {
    NNS_G3dGeFlushBuffer();
    DrawAtEachRoundedPosition();
    {
        Vector drawPos = mPos;
        drawPos.z = drawPos.z - 0x400;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    }
    ConcatRotationMatrixZ(&gScratchMatrix, mAngle);
    mKuruma4Nsbmd.mDrawMatrix = gScratchMatrix;
    static Vector unitScale(0x1000, 0x1000, 0x1000);
    mKuruma4Nsbmd.DrawWithScale(&unitScale);
}

BOOL Kuruma4::SetCurrentFunc(Kuruma4Fn newFunc, s32 funcArgument) {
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

void Kuruma4::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void Kuruma4::ReduceAnglePerCallTowardZero() {
    s32 anglePerCall = mAnglePerCall;
    if (anglePerCall < 0) {
        anglePerCall = anglePerCall + 4;
        if (anglePerCall > 0) {
            anglePerCall = 0;
        }
    } else {
        anglePerCall = anglePerCall - 4;
        if (anglePerCall < 0) {
            anglePerCall = 0;
        }
    }
    mAnglePerCall = anglePerCall;
}

void Kuruma4::UpdateAnglePerCallFromRider() {
    s16 angle;
    if (TryGetRiderLineAngle(&angle) != 0) {
        angle = angle + 0x4000;
        if (angle < -0x200 && angle > -0x7e00) {
            mAnglePerCall = mAnglePerCall + 12;
            ReduceAnglePerCallTowardZero();
            return;
        }
        if (angle > 0x200 && angle < 0x7e00) {
            mAnglePerCall = mAnglePerCall - 12;
            ReduceAnglePerCallTowardZero();
            return;
        }
        if ((u16) (s16) (angle - 0x7e00) <= 0x400) {
            ReduceAnglePerCallTowardZero();
            return;
        }
        if ((u16) (s16) (mAnglePerCall + 0x48) > 0x90) {
            return;
        }
        s16 anglePerCall;
        if (angle < 0) {
            anglePerCall = 0x48;
            angle += 0x48;
            if (angle > 0) {
                anglePerCall -= angle;
            }
        } else {
            anglePerCall = -0x48;
            angle -= 0x48;
            if (angle < 0) {
                anglePerCall = anglePerCall - angle;
            }
        }
        mAnglePerCall = anglePerCall;
    } else {
        ReduceAnglePerCallTowardZero();
    }
}

BOOL Kuruma4::AdvanceHiddenState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mDrawFunc = &Kuruma4::NopDraw;
        RemoveLinesFromList2();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            SetCurrentFunc(&Kuruma4::AdvanceShownState, 0);
        }
    }
    return TRUE;
}

BOOL Kuruma4::AdvanceShownState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        mAngle = -0x1000;
        mAnglePerCall = 0;
        if (mIsFollowingTiles != 0) {
            {
                PlaneVector startPos(mPos.x, mPos.y);
                mTileFollower.InitAtPosWithSpeed(&startPos, 0, 1);
            }
            mTileFollower.StartOnLeftTileOrFall();
        }
        AddLinesToList();
        mDrawFunc = &Kuruma4::FlushBufferAndDrawWithModel;
    } else if (step != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&Kuruma4::AdvanceHiddenState, 0);
        } else {
            Vector prevPos = mPos;
            s16 prevAngle = mAngle;
            u8 isFollowingTiles = mIsFollowingTiles;
            UpdateAnglePerCallFromRider();
            if (mAnglePerCall < -0x100) {
                mAnglePerCall = -0x100;
            } else if (mAnglePerCall > 0x100) {
                mAnglePerCall = 0x100;
            }
            mAngle = mAngle + mAnglePerCall;
            s32 speed = -mAnglePerCall << 3;
            if (isFollowingTiles == 0) {
                mPos.x = mPos.x + speed;
            } else {
                mTileFollower.SetSpeedWithDirection(speed);
                mTileFollower.AdvanceUnlessStopped();
                PlaneVector followerPos = mTileFollower.GetPos();
                mPos.x = followerPos.mX;
                mPos.y = followerPos.mY;
            }
            UpdateLineOffsetsAndPositions();
            if (IsAnyLineSideOnTileBit() != 0) {
                mAngle = prevAngle;
                mAnglePerCall = 0;
                mPos.x = prevPos.x;
                mPos.y = prevPos.y;
                mPos.z = prevPos.z;
                UpdateLineOffsetsAndPositions();
                if (isFollowingTiles != 0) {
                    PlaneVector restorePos(prevPos.x, prevPos.y);
                    mTileFollower.SetPos(&restorePos);
                }
            }
            AddCrossingRipplesForLines();
            SetPrevPositions();
        }
    }
    return TRUE;
}

s32 Kuruma4::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mKurumaLiftNsbtx.SetupWithFlipBits(0);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAngle = -0x1000;
    mAnglePerCall = 0;
    InitLines();
    UpdateLineOffsetsAndPositions();
    SetPrevPositions();
    u32 params = mCreationParam;
    mIsFollowingTiles = (params & 0x100000) >> 20;
    mCurrentFunc = 0;
    u32 gateBit = params & 0x10000000;
    mFlagGated = gateBit;
    if (gateBit != 0) {
        SetCurrentFunc(&Kuruma4::AdvanceHiddenState, 0);
    } else {
        SetCurrentFunc(&Kuruma4::AdvanceShownState, 0);
    }
    return TRUE;
}

BOOL Kuruma4::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    UpdateLinePointsFromOwner();
    return TRUE;
}

s32 Kuruma4::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 Kuruma4::Release() {
    RemoveLinesFromList();
    return TRUE;
}
