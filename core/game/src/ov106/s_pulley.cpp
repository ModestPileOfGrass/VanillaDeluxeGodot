#include "ov106/n_lift_line_quad.h"
#include "autoload_2/process_kinds.h"
#include "ov010/load_three_part_quad_texture_file.h"
#include "autoload_2/process_create_delete.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/smoothed_value.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_4.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/sound_requests.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov106/common.h"
#include "ov106/s_pulley.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

static const s32 data_ov106_unused[2] = {0, 0};

ProcessKindRecord gSPulleyRecord = {{CreateSPulley, 0xac, 0xd3}, LoadSPulleyFilesAndResetNextZIndex};

Process *CreateSPulley(void) {
    return new SPulley();
}

BOOL LoadSPulleyFilesAndResetNextZIndex(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_PULLEY_NSBMD, 0);
    LoadNLiftLineNsbtx();
    LoadThreePartQuadTextureFile();
    return ResetNextZIndex();
}

BOOL SPulley::TryCreateModelsOrLocateTexture() {
    if (mSPulleyNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_S_PULLEY_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mLiftLineQuad.TryLocateNLiftLineTexture();
}

void SPulley::DrawModelAtTwoPositions() {
    Vector drawPos(mPos);
    ModelRender *model = &mSPulleyNsbmd;
    drawPos.y = drawPos.y + 0x4000;
    drawPos.z = drawPos.z - 0x400;
    drawPos.x = mPos.x + 0x4000;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, mAngle);
    model->mDrawMatrix = gScratchMatrix;
    model->DrawWithScale(&mScale);
    drawPos.x = mPos.x + mPlatformSpacing - 0x4000;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, mAngle);
    model->mDrawMatrix = gScratchMatrix;
    model->DrawWithScale(&mScale);
}

void SPulley::NopDraw() {}

void SPulley::DrawModelThenFlushAndDrawQuads() {
    DrawModelAtTwoPositions();
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    s32 thirdQuadX;
    s32 secondX;
    s32 secondEndY;
    s32 posX = mPos.x;
    s32 posY = mPos.y;
    secondEndY = mOffsetY + (mPos.y - mOffsetYLimit);
    thirdQuadX = posX + 0x4000;
    s32 firstQuadSize = -(mOffsetY + 0x4000);
    secondX = posX + mPlatformSpacing;
    s32 posZ = mPos.z;
    reg_G3_MTX_PUSH = 0;
    {
        Vector firstQuadPos;
        firstQuadPos.SetComponents(posX, posY + 0x4000, posZ - 0x800);
        firstQuadPos.x &= -0x1000;
        firstQuadPos.y &= -0x1000;
        mLiftLineQuad.DrawQuadAtPosition(&firstQuadPos, firstQuadSize & -0x1000, 0);
    }
    reg_G3_MTX_POP = 1;
    reg_G3_MTX_PUSH = 0;
    {
        Vector secondQuadPos;
        s32 secondQuadY = posY + 0x4000;
        secondQuadPos.z = posZ - 0x800;
        s32 secondQuadSize = secondEndY - secondQuadY;
        secondQuadPos.y = secondQuadY;
        secondQuadPos.y = secondQuadPos.y & -0x1000;
        secondQuadPos.x = secondX;
        secondQuadPos.x = secondQuadPos.x & -0x1000;
        mLiftLineQuad.DrawQuadAtPosition(&secondQuadPos, secondQuadSize & -0x1000, 0);
    }
    reg_G3_MTX_POP = 1;
    reg_G3_MTX_PUSH = 0;
    {
        Vector thirdQuadPos;
        thirdQuadPos.z = posZ - 0x800;
        thirdQuadPos.x = thirdQuadX;
        thirdQuadPos.x = thirdQuadPos.x & -0x1000;
        thirdQuadPos.y = posY + 0x8000;
        thirdQuadPos.y = thirdQuadPos.y & -0x1000;
        mLiftLineQuad.DrawQuadAtPosition(&thirdQuadPos, ((secondX - 0x4000) - thirdQuadX) & -0x1000, 0xc000);
    }
    reg_G3_MTX_POP = 1;
}

BOOL SPulley::SetCurrentFunc(SPulleyFn newFunc, s32 funcArgument) {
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

void SPulley::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void SPulley::ClearPlatforms() {
    PlatformRef *platform = mPlatforms;
    PlatformRef *platformsEnd = platform + 2;
    for (; platform < platformsEnd; platform++) {
        platform->SetPlatform(NULL);
    }
}

void SPulley::CreatePlatforms() {
    Vector platformPos(mPos);
    PlatformRef *platforms = mPlatforms;
    platformPos.y = mPos.y;
    platformPos.y = platformPos.y - mOffsetY;
    platformPos.y = platformPos.y - 0x8000;
    platforms[0].SetPlatform(
        CreateWithStartValuesAs<WavePlatform>(PROCESS_KIND_WAVE_PLATFORM, 3, &platformPos, NULL, NULL, NULL));
    platformPos.x = platformPos.x + mPlatformSpacing;
    platformPos.y = mOffsetY + (mPos.y - mOffsetYLimit);
    platformPos.y = platformPos.y - 0x8000;
    platforms[1].SetPlatform(
        CreateWithStartValuesAs<WavePlatform>(PROCESS_KIND_WAVE_PLATFORM, 3, &platformPos, NULL, NULL, NULL));
}

void SPulley::RequestEndAndClearPlatforms() {
    PlatformRef *platform = mPlatforms;
    PlatformRef *platformsEnd = platform + 2;
    for (; platform < platformsEnd; platform++) {
        platform->RequestEndAndClearPlatform();
    }
}

void SPulley::UpdatePlatformY() {
    mPlatforms[0].SetPlatformY(mPos.y - mOffsetY - 0x8000);
    mPlatforms[1].SetPlatformY(mOffsetY + (mPos.y - mOffsetYLimit) - 0x8000);
}

void SPulley::StartPlatformWaves() {
    PlatformRef *platform = mPlatforms;
    PlatformRef *platformsEnd = platform + 2;
    for (; platform < platformsEnd; platform++) {
        platform->StartWave();
    }
}

void SPulley::StartFallAndClearPlatforms() {
    PlatformRef *platform = mPlatforms;
    PlatformRef *platformsEnd = platform + 2;
    for (; platform < platformsEnd; platform++) {
        platform->StartFallAndClearPlatform();
    }
}

u32 SPulley::GetPlatformRiderBits() {
    PlatformRef *platform = mPlatforms;
    PlatformRef *platformsEnd = platform + 2;
    u32 bits = 0;
    for (; platform < platformsEnd; platform++) {
        bits <<= 1;
        bits |= platform->IsAnyRiderOn();
    }
    return bits;
}

BOOL SPulley::AdvanceHiddenState(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mDrawFunc = &SPulley::NopDraw;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            mOffsetY = mStartOffsetY;
            CreatePlatforms();
            UpdatePlatformY();
            SetCurrentFunc(&SPulley::AdvanceUntilRiderOn, 0);
        }
    }
    return TRUE;
}

BOOL SPulley::AdvanceUntilRiderOn(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mOffsetYPerCall = 0;
        mDrawFunc = &SPulley::DrawModelThenFlushAndDrawQuads;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            RequestEndAndClearPlatforms();
            SetCurrentFunc(&SPulley::AdvanceHiddenState, 0);
        } else {
            UpdatePlatformY();
            u32 platformRiderBits = GetPlatformRiderBits();
            if (platformRiderBits != 0) {
                PlatformRef *platformCursor = mPlatforms + 2;
                PlatformRef *firstPlatform = mPlatforms;
                do {
                    platformCursor--;
                    if ((platformRiderBits & 1) != 0) {
                        platformCursor->StartWave();
                    }
                    platformRiderBits >>= 1;
                } while (platformCursor > firstPlatform);
                SetCurrentFunc(&SPulley::AdvanceRiderOnTimer, 0);
            }
        }
    }
    return TRUE;
}

BOOL SPulley::AdvanceRiderOnTimer(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 4;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            RequestEndAndClearPlatforms();
            SetCurrentFunc(&SPulley::AdvanceHiddenState, 0);
        } else {
            UpdatePlatformY();
            if (GetPlatformRiderBits() != 0) {
                mTimer--;
                if (mTimer == 0) {
                    SetCurrentFunc(&SPulley::AdvanceMoveByRiders, 0);
                }
            } else {
                SetCurrentFunc(&SPulley::AdvanceUntilRiderOn, 0);
            }
        }
    }
    return TRUE;
}

BOOL SPulley::AdvanceMoveByRiders(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            RequestEndAndClearPlatforms();
            SetCurrentFunc(&SPulley::AdvanceHiddenState, 0);
        } else {
            u32 platformRiderBits = GetPlatformRiderBits();
            s32 prevOffsetYPerCall = mOffsetYPerCall;
            s32 matchingRiderBits = 0;
            s32 newOffsetYPerCall;
            switch (platformRiderBits) {
                case SPULLEY_RIDER_BITS_SECOND_PLATFORM:
                    newOffsetYPerCall = prevOffsetYPerCall - 85;
                    break;
                case SPULLEY_RIDER_BITS_FIRST_PLATFORM:
                    newOffsetYPerCall = prevOffsetYPerCall + 85;
                    break;
                default:
                    if (prevOffsetYPerCall < 0) {
                        newOffsetYPerCall = prevOffsetYPerCall + 320;
                        if (newOffsetYPerCall > 0) {
                            newOffsetYPerCall = matchingRiderBits;
                        }
                    } else {
                        newOffsetYPerCall = prevOffsetYPerCall - 320;
                        if (newOffsetYPerCall < 0) {
                            newOffsetYPerCall = matchingRiderBits;
                        }
                    }
                    break;
            }
            if (newOffsetYPerCall < -0x1800) {
                newOffsetYPerCall = -0x1800;
            } else if (newOffsetYPerCall > 0x1800) {
                newOffsetYPerCall = 0x1800;
            }
            if ((newOffsetYPerCall > 0 && prevOffsetYPerCall < 0) ||
                (newOffsetYPerCall < 0 && prevOffsetYPerCall > 0)) {
                newOffsetYPerCall = 0;
            }
            mOffsetY = mOffsetY + newOffsetYPerCall;
            if (mOffsetY > mOffsetYLimit) {
                mOffsetY = mOffsetYLimit;
                matchingRiderBits = platformRiderBits & SPULLEY_RIDER_BITS_FIRST_PLATFORM;
                newOffsetYPerCall = 0;
            } else if (mOffsetY < 0) {
                newOffsetYPerCall = 0;
                mOffsetY = newOffsetYPerCall;
                matchingRiderBits = platformRiderBits & SPULLEY_RIDER_BITS_SECOND_PLATFORM;
            }
            if (newOffsetYPerCall != 0) {
                Vector soundPos(mPos);
                soundPos.x = soundPos.x + (mPlatformSpacing >> 1);
                StartSoundIdUnlessRunning(SE_OBJ_LIFT_TENBIN, &soundPos);
            }
            mOffsetYPerCall = newOffsetYPerCall;
            UpdatePlatformY();
            if (matchingRiderBits != 0) {
                mScorePos.x = 0;
                mScorePos.y = 0;
                mScorePos.z = 0;
                mRiderSlot = -1;
                PlatformRef *platform = mPlatforms;
                PlatformRef *platformsEnd = platform + 2;
                do {
                    for (u32 slot = 0; slot < 2; slot++) {
                        if (platform->IsRiderOn(slot) != 0) {
                            Vector *platformPosPtr = platform->GetPlatformPos();
                            if (platformPosPtr != NULL) {
                                mScorePos.x = platformPosPtr->x;
                                mScorePos.y = platformPosPtr->y;
                                mScorePos.z = platformPosPtr->z;
                                mScorePos -= mPos;
                            }
                            mRiderSlot = slot;
                            break;
                        }
                    }
                    if (mRiderSlot >= 0) {
                        break;
                    }
                    platform++;
                } while (platform < platformsEnd);
                SetCurrentFunc(&SPulley::AdvanceWaveAndScoreState, 0);
            } else if (mOffsetYPerCall == 0 && platformRiderBits == 0) {
                SetCurrentFunc(&SPulley::AdvanceUntilRiderOn, 0);
            }
        }
    }
    return TRUE;
}

BOOL SPulley::AdvanceWaveAndScoreState(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 16;
        StartPlatformWaves();
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        s32 riderSlot = mRiderSlot;
        if (riderSlot >= 0) {
            AddScoreAtOffsetUnlessTwoSlots(4, mScorePos.x, mScorePos.y, riderSlot);
        }
    } else {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            RequestEndAndClearPlatforms();
            SetCurrentFunc(&SPulley::AdvanceHiddenState, 0);
        }
        mTimer--;
        if (mTimer == 0) {
            SetCurrentFunc(&SPulley::AdvanceFallState, 0);
        }
    }
    return TRUE;
}

BOOL SPulley::AdvanceFallState(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        StartFallAndClearPlatforms();
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&SPulley::AdvanceHiddenState, 0);
        }
    }
    return TRUE;
}

s32 SPulley::TryInitOnCreate() {
    ClearPlatforms();
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    WriteTextureParams(&mLiftLineQuad.mTexture, &mLiftLineQuad.mTextureParams, 0, 0, 0);
    u32 createParam = mCreationParam;
    s32 startOffsetNibble = (createParam & 0xf00) >> 8;
    mPlatformSpacing = (createParam & 0xf) << 16;
    s32 startOffsetY = (startOffsetNibble * 16 - 8) << 12;
    mStartOffsetY = startOffsetY;
    mOffsetYLimit = startOffsetY + (((createParam & 0xf0) - 8) << 12);
    mCurrentFunc = 0;
    s32 flagGatedBit = createParam & 0x10000000;
    mFlagGated = flagGatedBit;
    if (flagGatedBit != 0) {
        SetCurrentFunc(&SPulley::AdvanceHiddenState, 0);
    } else {
        mOffsetY = mStartOffsetY;
        CreatePlatforms();
        UpdatePlatformY();
        SetCurrentFunc(&SPulley::AdvanceUntilRiderOn, 0);
    }
    return TRUE;
}

BOOL SPulley::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    s32 scaledOffsetYPerCall = ((s64) mOffsetYPerCall * 0x0a2f98c7 + 0x80000000) >> 32;
    mAngle += (scaledOffsetYPerCall << 20) >> 16;
    return TRUE;
}

s32 SPulley::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 SPulley::Release() {
    RequestEndAndClearPlatforms();
    return TRUE;
}
