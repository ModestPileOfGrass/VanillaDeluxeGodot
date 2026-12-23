#include "ov080/gamaguchi.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov080/gasagoso.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/course_scene.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/common.h"
#include "neighbor_slope_rules.h"
#include "ov080/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "autoload_2/vector_arithmetic.h"
#include "signed_word_pair.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mHopStep: the phases of one hop.
#define GAMAGUCHI_HOP_STEP_IN_AIR 0
#define GAMAGUCHI_HOP_STEP_ANIMATION_END 1
#define GAMAGUCHI_HOP_STEP_WAIT_FOR_JUMP_FRAME 2

Process *CreateGamaguchi() {
    return new Gamaguchi();
}

BOOL LoadGamaguchiFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GAMAGUCHI_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GAMAGUCHI_NSBCA, 0);
    return TRUE;
}

BOOL Gamaguchi::SetCurrentFunc(GamaguchiFn *newFuncEntry) {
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

void Gamaguchi::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gGamaguchiUntilWithinFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Gamaguchi::CreateCoinAtOffsetY() {
    Vector position(mPos.x, mPos.y + 0x8000, 0);
    CreateWithStartValues(PROCESS_KIND_COIN, 3, &position, NULL, NULL, NULL);
}

static inline BOOL IsGamaguchiFuncEntryEqual(GamaguchiFn *firstEntry, GamaguchiFn *secondEntry) {
    if (firstEntry == secondEntry) {
        return TRUE;
    }
    return FALSE;
}

static inline void CreateEmitterAboveSelf(Gamaguchi *gamaguchi, u32 emitterId) {
    Vector emitterPos(gamaguchi->mPos.x, gamaguchi->mPos.y + 0xc000, gamaguchi->mPos.z);
    CreateEmitterAt(emitterId, &emitterPos);
}

void Gamaguchi::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    BOOL isPulseScaleYEntry = FALSE;
    if (IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gPulseScaleYThenHopFuncEntry)) {
        isPulseScaleYEntry = TRUE;
    }
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, isPulseScaleYEntry != 0);
    if (stompResult != 0) {
        if (stompResult == 2) {
            return;
        }
        RequestStomp(reactiveObject);
        return;
    }
    if (ResolveBlueShellSlideContact(collider, reactiveObject) != 0) {
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    u8 isRightOfOther = IsRightOfOther(reactiveObject);
    mReflectTimer = 2;
    mDrawAngleY = gFacingAngleY[isRightOfOther];
}

void Gamaguchi::ReactToStomp() {
    if (IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gPulseScaleYThenHopFuncEntry)) {
        return;
    }
    StartSoundId(SE_EMY_GAMA_FUMARE, &mPos);
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mStompCount = mStompCount + 1;
    if (mStompCount >= 3) {
        SetCurrentFunc(&gGamaguchiHideThenEndFuncEntry);
        StartSoundId(SE_EMY_GAMA_LAST, &mPos);
        return;
    }
    SetCurrentFunc(&gPulseScaleYThenHopFuncEntry);
    mIsFogEnabled = 1;
    mFogTimer = 0x11;
    CreateCoinAtOffsetY();
}

void Gamaguchi::ReactToGroundPoundDive() {
    CreateEmitterAboveSelf(this, 0x6c);
    CreateEmitterAboveSelf(this, 0x6d);
    mDefeated = 1;
    mCollider.RemoveFromColliderList();
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
    if (slotPlayer->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
        slotPlayer->mStompChainCount = slotPlayer->mStompChainCount + 1;
    }
    slotPlayer->mStompJumpKind = slotPlayer->mStompJumpKind + 1;
    slotPlayer->mStompJumpKind = slotPlayer->mStompJumpKind % 4;
    if (slotPlayer->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
        slotPlayer->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
    }
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mStompChainCount, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffset(slotPlayer->mStompChainCount, 0, 0x18000, mOwnerSlot);
    }
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    CreateCoinAtOffsetY();
    SetCurrentFunc(&gGamaguchiHandler);
}

void Gamaguchi::ReactToProjectile() {
    if (IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gGamaguchiUntilWithinFuncEntry)) {
        SetCurrentFunc(&gGamaguchiFallFuncEntry);
        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
        mFaceNearestTimer = 0x5a;
        return;
    }
    if (mFogTimer == 0) {
        mProjectileReactCount = mProjectileReactCount + 1;
        if (mProjectileReactCount >= 5) {
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
            SetCurrentFunc(&gGamaguchiHideThenEndFuncEntry);
            StartSoundId(SE_EMY_GAMA_LAST, &mPos);
            return;
        }
        mIsFogEnabled = 1;
        mFogTimer = 0x28;
        CreateCoinAtOffsetY();
        if (!IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gGamaguchiHopWithSoundFuncEntry) &&
            !IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gPulseScaleYThenHopFuncEntry) &&
            !IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gGamaguchiHideThenEndFuncEntry)) {
            mFaceNearestTimer = 0x5a;
            SetCurrentFunc(&gGamaguchiHopWithSoundFuncEntry);
        }
        if (IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gGamaguchiHopWithSoundFuncEntry)) {
            if (mHopStep == GAMAGUCHI_HOP_STEP_WAIT_FOR_JUMP_FRAME) {
                mIsHopInPlace = 0;
            }
            mFaceNearestTimer = 0x5a;
        }
        StartSoundId(SE_EMY_PAKKUN_DAMAGE, &mPos);
        return;
    }
    StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
}

BOOL Gamaguchi::AdvanceUntilPlayerWithin() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (IsPlayerWithinXYDistance(0x50000, 0x40000) != 0) {
            SetCurrentFunc(&gGamaguchiFallFuncEntry);
            Vector emitterPos(mPos.x, mPos.y + 0xc000, mPos.z);
            CreateEmitterAt(0x6b, &emitterPos);
        }
    }
    return TRUE;
}

BOOL Gamaguchi::AdvanceAnimationUntilPlayerWithin() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mModel.StartAnimation(2, 0, 0x800, 0);
    } else if (step != FUNC_STEP_EXIT) {
        if (IsPlayerWithinXYDistance(0x50000, 0x40000) != 0) {
            SetCurrentFunc(&gGamaguchiFallFuncEntry);
        }
        AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing);
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gamaguchi::AdvanceFallUntilFirstTimerEnds() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mFirstTimer = 4;
        mFacing = GetNearestHorizontalSignBit(this, &mPos) ^ 1;
        mRotation.mAngleY = gFacingAngleY[mFacing];
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshContactFlags(0);
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mFirstTimer == 0) {
            mFaceNearestTimer = 0;
            SetCurrentFunc(&gGamaguchiHopWithSoundFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gamaguchi::AdvanceHopWithSoundAndEmitters() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(0, 0x40000000, 0x1000, 0);
        mFacing = GetNearestHorizontalSignBit(this, &mPos) ^ 1;
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mVelocity.x = gGamaguchiHopVelocityXByFacing[mFacing];
        mVelocity.y = 0x4000;
        mVelocity.z = 0;
        StartSoundId(SE_EMY_GAMA_JUMP, &mPos);
        mHopStep = GAMAGUCHI_HOP_STEP_IN_AIR;
        mIsHopInPlace = 0;
        Vector firstStepEmitterPos(mPos.x + gGamaguchiEmitterOffsetXByFacing[mFacing], mPos.y, mPos.z);
        CreateEmitterAt(0x6e, &firstStepEmitterPos);
    } else if (step != FUNC_STEP_EXIT) {
        if (mFaceNearestTimer != 0) {
            mFaceNearestTimer = mFaceNearestTimer - 1;
        }
        s32 hopStarted = 0;
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            if (mHopStep == GAMAGUCHI_HOP_STEP_IN_AIR) {
                mHopStep = GAMAGUCHI_HOP_STEP_ANIMATION_END;
                mVelocity.x = 0;
            }
            if (mHopStep == GAMAGUCHI_HOP_STEP_ANIMATION_END && mModel.mFrameIndexCounter.IsAtEnd() == 1) {
                mModel.mFrameIndexCounter.mFramePosition = 0;
                mHopStep = GAMAGUCHI_HOP_STEP_WAIT_FOR_JUMP_FRAME;
                if (mFaceNearestTimer != 0) {
                    mFacing = GetNearestHorizontalSignBit(this, &mPos);
                    mModel.mFrameIndexCounter.mSpeedPerCall = 0x1000;
                    mIsHopInPlace = 0;
                } else if (mIsHopInPlace == 0) {
                    if (IsPlayerWithinDistance(0x80000) == 0) {
                        mFacing = GetNearestHorizontalSignBit(this, &mPos);
                        mModel.mFrameIndexCounter.mSpeedPerCall = 0x1000;
                        mIsHopInPlace = 1;
                    }
                } else if (IsPlayerWithinDistance(0x50000) != 0) {
                    mFacing = GetNearestHorizontalSignBit(this, &mPos);
                    mModel.mFrameIndexCounter.mSpeedPerCall = 0x1000;
                    mIsHopInPlace = 0;
                }
            }
            if (mHopStep == GAMAGUCHI_HOP_STEP_WAIT_FOR_JUMP_FRAME &&
                ((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) == 0x8000) {
                if (mIsHopInPlace != 0) {
                    mVelocity.x = 0;
                    mVelocity.y = 0x3000;
                    mVelocity.z = 0;
                    hopStarted = 1;
                } else {
                    mFacing = GetNearestHorizontalSignBit(this, &mPos) ^ 1;
                    mVelocity.x = gGamaguchiHopVelocityXByFacing[mFacing];
                    mVelocity.y = 0x4000;
                    mVelocity.z = 0;
                    hopStarted = 1;
                }
                mHopStep = GAMAGUCHI_HOP_STEP_IN_AIR;
            }
        }
        if (mMainTileContact.RefreshContactFlags(0) != 0) {
            mVelocity.y = -mVelocity.y;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
        }
        if (hopStarted != 0) {
            StartSoundId(SE_EMY_GAMA_JUMP, &mPos);
            Vector hopEmitterPos(mPos.x + gGamaguchiEmitterOffsetXByFacing[mFacing], mPos.y, mPos.z);
            CreateEmitterAt(0x6e, &hopEmitterPos);
        }
        AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing);
        if (((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) != 0x8000 ||
            mHopStep != GAMAGUCHI_HOP_STEP_IN_AIR) {
            if (!IsGamaguchiFuncEntryEqual(mCurrentFuncEntry, &gGamaguchiAnimationUntilWithinFuncEntry)) {
                mModel.mFrameIndexCounter.AdvanceFrame();
            }
        }
    }
    return TRUE;
}

BOOL Gamaguchi::AdvancePulseScaleYThenHop() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mFirstTimer = 0x20;
        mPulseTimer = 4;
        mPulseIndex = 0;
        mIsPulseShrinking = 0;
        mPulseStepCount = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshContactFlags(0);
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mPulseTimer != 0) {
            mPulseTimer = mPulseTimer - 1;
        }
        if (mPulseTimer == 0) {
            mPulseTimer = 4;
            if (mIsPulseShrinking == 0) {
                mScale.y = mScale.y + gGamaguchiScaleYPulseAmounts[mPulseIndex];
            } else {
                mScale.y = mScale.y - gGamaguchiScaleYPulseAmounts[mPulseIndex];
            }
            mPulseStepCount = mPulseStepCount + 1;
            if (mPulseStepCount >= 4) {
                mPulseStepCount = 0;
                mIsPulseShrinking = mIsPulseShrinking ^ 1;
                if (mIsPulseShrinking == 0) {
                    mPulseIndex = mPulseIndex + 1;
                    if (mPulseIndex >= 3) {
                        mPulseIndex = 3;
                    }
                }
            }
        }
        if (mFirstTimer == 0) {
            mFaceNearestTimer = 0;
            mScale.y = 0x1800;
            SetCurrentFunc(&gGamaguchiHopWithSoundFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gamaguchi::AdvanceHideThenEndWithContent() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVisible = 0;
        mCoinCreateCount = 0;
    } else if (step != FUNC_STEP_EXIT) {
        RequestEndAndAdjustEntry(1);
        CreateEmitterAboveSelf(this, 0x6c);
        CreateEmitterAboveSelf(this, 0x6d);
        Vector contentPos(mPos.x, mPos.y + 0x10000, 0);
        CreateContentObjectBySlotSide(&contentPos, 3, GetCurrentSlotObject()->mOwnerSlot, 0x30000000, 1, 0);
    }
    return TRUE;
}

BOOL Gamaguchi::AdvanceCreateCoinsThenRequestEnd() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVisible = 0;
        mCoinCreateCount = 0;
    } else if (step != FUNC_STEP_EXIT) {
        mCoinCreateCount = mCoinCreateCount + 1;
        if (mCoinCreateCount >= 5) {
            RequestEndAndAdjustEntry(1);
        } else {
            CreateCoinAtOffsetY();
        }
    }
    return TRUE;
}

BOOL Gamaguchi::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdFileData = FindSlotFileData(FILE_ENEMY_GAMAGUCHI_NSBMD);
    NNSG3dResFileHeader *nsbcaFileData = FindSlotFileData(FILE_ENEMY_GAMAGUCHI_NSBCA);
    if (mModel.TryInitModelAndAnm(nsbmdFileData, nsbcaFileData, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 Gamaguchi::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1800;
    mScale.y = 0x1800;
    mScale.z = 0x1800;
    mMainTileContact.SetBoundsFromObject(this, &gGamaguchiTopBounds, &gGamaguchiUndersideBounds, &gGamaguchiSideBounds,
                                         NULL);
    mCollider.SetupCollider(this, &gGamaguchiColliderParams, 0);
    mCollider.AddToColliderList();
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x10000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x10000;
    mCenterOffset.z = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x40;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mTargetVelocity.x = 0x4000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = -0x300;
    mStompCount = 0;
    mFogTimer = 0;
    mFaceNearestTimer = 0;
    mProjectileReactCount = 0;
    SetCurrentFunc(&gGamaguchiUntilWithinFuncEntry);
    return TRUE;
}

BOOL Gamaguchi::AdvanceNormalState() {
    if (mFogTimer != 0) {
        mFogTimer = mFogTimer - 1;
        if (mFogTimer == 1) {
            mIsFogEnabled = 0;
        }
    }
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

s32 Gamaguchi::DrawObject() {
    if (mCurrentFuncEntry == &gGamaguchiUntilWithinFuncEntry) {
        u8 cycleFrameIndex = gCycleFrameIndex;
        u8 stateDrawFlags = ComputeStateDrawFlags(0);
        AddMainOamEntriesScrolled(gFileTableSlot9Tables5[cycleFrameIndex + 15], mPos.x, mPos.y + 0x8000, stateDrawFlags,
                                  0, 3, NULL, 0, NULL, 0);
    } else {
        AnimatedModelObject::DrawObject();
    }
    return TRUE;
}

GamaguchiFn gGamaguchiUntilWithinFuncEntry = &Gamaguchi::AdvanceUntilPlayerWithin;
GamaguchiFn gGamaguchiAnimationUntilWithinFuncEntry = &Gamaguchi::AdvanceAnimationUntilPlayerWithin;
GamaguchiFn gGamaguchiFallFuncEntry = &Gamaguchi::AdvanceFallUntilFirstTimerEnds;
GamaguchiFn gGamaguchiHopWithSoundFuncEntry = &Gamaguchi::AdvanceHopWithSoundAndEmitters;
GamaguchiFn gPulseScaleYThenHopFuncEntry = &Gamaguchi::AdvancePulseScaleYThenHop;
GamaguchiFn gGamaguchiHideThenEndFuncEntry = &Gamaguchi::AdvanceHideThenEndWithContent;
GamaguchiFn gGamaguchiHandler = &Gamaguchi::AdvanceCreateCoinsThenRequestEnd;

const s32 gGamaguchiHopVelocityXByFacing[2] = {0x1e00, -0x1e00};
const s32 gGamaguchiEmitterOffsetXByFacing[2] = {-0x34cc, 0x34cc};
const TileBoundsRecord gGamaguchiUndersideBounds = {0, 0, 0x10000};
const TileBoundsRecord gGamaguchiSideBounds = {0, 0xc000, 0x8000};
const TileBoundsRecord gGamaguchiTopBounds = {0, 0, 0};
const s32 gGamaguchiScaleYPulseAmounts[4] = {0x280, 0x280, 0x200, 0x180};
const ColliderParams gGamaguchiColliderParams = {0, 0xc000, 0xc000, 0xc000, 4,
                                                 0, 0x93,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
ProcessKindRecord gGamaguchiRecord = {{CreateGamaguchi, 0x76, 0x88}, LoadGamaguchiFiles};
