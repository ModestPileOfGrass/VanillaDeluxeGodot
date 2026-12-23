#include "ov071/kabochan.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "neighbor_slope_rules.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/slot_players.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov071/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gKabochanRecord = {{CreateKabochan, 0x7f, 0xb8}, LoadKabochanFilesAndTexPlttBase};
const TileBoundsRecord gKabochanTopBounds = {0, 0, 0};
const TileBoundsRecord gKabochanUndersideBounds = {0, 0, 0x10000};
const TileBoundsRecord gKabochanSideBounds = {0, 0x8000, 0x8000};
const ColliderParams gKabochanColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                                0, 0xd3,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
// PORT: two numbers in the original. Higher indexes read the tables behind it: gKabochanAngleYPerCallByFacing, gKabochanAngleYTable.
const u16 gKabochanPaletteOffsetByIndex[] = {0, 0x20, 0x200, 0xfe00, 0x2000, 0xe000};
const s16 gKabochanAngleYPerCallByFacing[] = {0x200, -0x200};
const s16 gKabochanAngleYTable[] = {0x2000, -0x2000};

Process *CreateKabochan(void) {
    return new Kabochan;
}

BOOL LoadKabochanFilesAndTexPlttBase(void) {
    void *modelFile = AcquireHeapFileInActiveSlots(FILE_ENEMY_KABOCHAN_NSBMD, 0);
    if (modelFile != NULL) {
        NNSG3dResMdlSet *modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFile);
        NNSG3dResDictEntryHeader *modelDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
        NNSG3dResMdl *model = PTR_AT(NNSG3dResMdl, modelSet, modelDictEntry->mUnk_04);
        NNSG3dResMat *materialSet = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
        NNSG3dResDictEntryHeader *materialDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
        NNSG3dResMatData *materialData = PTR_AT(NNSG3dResMatData, materialSet, materialDictEntry->mUnk_04);
        gKabochanTexPlttBase = materialData->mTexPlttBase;
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KABOCHAN_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KABOCHAN_NSBTP, 0);
    return TRUE;
}

BOOL Kabochan::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdData = FindSlotFileData(FILE_ENEMY_KABOCHAN_NSBMD);
    NNSG3dResFileHeader *nsbcaData = FindSlotFileData(FILE_ENEMY_KABOCHAN_NSBCA);
    if (mKabochanNsbmdAndNsbca.TryInitModelAndAnm(nsbmdData, nsbcaData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *nsbtpData = FindSlotFileData(FILE_ENEMY_KABOCHAN_NSBTP);
    return ((AnimationHolder *) &mKabochanNsbtp)
               ->InitAnimationObject(&mKabochanNsbmdAndNsbca.mRenderObject, nsbtpData, 0,
                                     mKabochanNsbmdAndNsbca.mTextureResource) != 0;
}

BOOL Kabochan::SetCurrentFunc(KabochanFn newFunc, s32 funcArgument) {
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

void Kabochan::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Kabochan::AdvanceMoveUntilSideContact, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Kabochan::TryClaimContactFromPlayer(Collider *firstCollider, Collider *secondCollider) {
    if (secondCollider->mOwner->mGroup != 1) {
        return FALSE;
    }
    return ReactiveObject::TryClaimContactFromPlayer(firstCollider, secondCollider);
}

void Kabochan::ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject) {
    s32 halfOverlapColumn = mCollider.mHalfOverlapColumns[4];
    u8 facing = mFacing;
    if ((facing == 1 && halfOverlapColumn > 0) || (facing == 0 && halfOverlapColumn < 0)) {
        KabochanFn flipFunc = &Kabochan::AdvanceFlipFacingAndRotateYaw;
        BOOL isFlipping = mCurrentFunc == flipFunc;
        if (isFlipping != 0) {
            return;
        }
        SetCurrentFunc(&Kabochan::AdvanceFlipFacingAndRotateYaw, 0);
    }
}

void Kabochan::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (reactiveObject->mPower == SLOT_PLAYER_STATE_POWER_TINY && stompResult != 1) {
            return;
        }
        if (mStompsRemaining != 0) {
            mStompsRemaining = mStompsRemaining - 1;
        }
        mKabochanNsbtp.mAnimationObject->mFrame = 0x1000;
        if (mStompsRemaining == 0) {
            StartSoundId(SE_EMY_KABO_BREAK, &mPos);
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
            return;
        }
        StartSoundId(SE_EMY_KABO_HIBI, &mPos);
        mPulseTimer = 0x20;
        mPulseScale = 0x1000;
        mVelocity.x = mVelocity.x << 1;
        mAnimationSpeed = mAnimationSpeed << 1;
        mKabochanNsbmdAndNsbca.StartAnimation(0, 0, mAnimationSpeed, 0);
        Vector emitterPos;
        s32 emitterY = mPos.y + 0x8000;
        emitterPos.x = mPos.x;
        emitterPos.y = emitterY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0x4f, &emitterPos);
        CreateEmitterAt(0x50, &emitterPos);
        return;
    }
    s32 halfOverlapColumn = collider->mHalfOverlapColumns[0];
    u8 overlapSignBit = (halfOverlapColumn & 0x80000000) >> 31;
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        if (halfOverlapColumn > 0 && reactiveObject->mMoveSpeed > 0) {
            reactiveObject->mMoveSpeed = 0;
        } else if (halfOverlapColumn < 0 && reactiveObject->mMoveSpeed < 0) {
            reactiveObject->mMoveSpeed = 0;
        }
        if (mFacing == overlapSignBit) {
            return;
        }
        KabochanFn flipFunc = &Kabochan::AdvanceFlipFacingAndRotateYaw;
        BOOL isFlipping = mCurrentFunc == flipFunc;
        if (isFlipping != 0) {
            return;
        }
        SetCurrentFunc(&Kabochan::AdvanceFlipFacingAndRotateYaw, 0);
    } else {
        if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
            return;
        }
        u8 previousFacing = mFacing;
        u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        KabochanFn flipFunc = &Kabochan::AdvanceFlipFacingAndRotateYaw;
        BOOL isFlipping = mCurrentFunc == flipFunc;
        if (isFlipping != 0) {
            mFacing = nearestHorizontalSignBit;
            if (gKabochanAngleYPerCallByFacing[nearestHorizontalSignBit] > 0) {
                mRotation.mAngleY = ANGLE_EIGHTH_TURN;
                mVelocity.x = 0x800;
            } else {
                mRotation.mAngleY = -ANGLE_EIGHTH_TURN;
                mVelocity.x = -0x800;
            }
        } else if (nearestHorizontalSignBit != previousFacing) {
            mFacing = nearestHorizontalSignBit;
            mVelocity.x = -mVelocity.x;
            mRotation.mAngleY = gKabochanAngleYTable[nearestHorizontalSignBit];
        }
        SetCurrentFunc(&Kabochan::AdvanceMoveUntilSideContact, 0);
    }
}

void Kabochan::ReactToStomp() {
    Vector emitterPos;
    s32 emitterY = mPos.y + 0x8000;
    emitterPos.x = mPos.x;
    emitterPos.y = emitterY;
    emitterPos.z = 0x200000;
    CreateEmitterAt(0x4c, &emitterPos);
    CreateEmitterAt(0x4d, &emitterPos);
    CreateEmitterAt(0x4e, &emitterPos);
    RequestEndAndAdjustEntry(1);
}

BOOL Kabochan::AdvanceMoveUntilSideContact(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mKabochanNsbmdAndNsbca.StartAnimation(0, 0, mAnimationSpeed, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 topContact = mMainTileContact.RefreshTopContactWithLine();
        u32 sideContactFlags = mMainTileContact.RefreshSideContactFlags(&mVelocity.x, 0);
        if (topContact != 0) {
            mVelocity.y = 0;
        }
        if (sideContactFlags != 0) {
            SetCurrentFunc(&Kabochan::AdvanceFlipFacingAndRotateYaw, 0);
        }
        mKabochanNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Kabochan::AdvanceFlipFacingAndRotateYaw(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mFacing = mFacing ^ 1;
        mVelocity.x = -mVelocity.x;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        u8 facing = mFacing;
        mRotation.mAngleY = mRotation.mAngleY + gKabochanAngleYPerCallByFacing[facing];
        if (mRotation.mAngleY == gKabochanAngleYTable[facing]) {
            SetCurrentFunc(&Kabochan::AdvanceMoveUntilSideContact, 0);
        }
        AdvanceVelocityY();
        Vector moveOffset(0, mVelocity.y, 0);
        AddPosVector(&moveOffset);
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mKabochanNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

s32 Kabochan::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    mKabochanNsbtp.mAnimationObject->mFrame = 0;
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mVerticalAcceleration = -0x300;
    mStompsRemaining = 2;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    if (mFacing == FACING_RIGHT) {
        mRotation.mAngleY = ANGLE_EIGHTH_TURN;
        mVelocity.x = 0x800;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else {
        mRotation.mAngleY = -ANGLE_EIGHTH_TURN;
        mVelocity.x = -0x800;
        mVelocity.y = 0;
        mVelocity.z = 0;
    }
    mTargetVelocity.x = 0x1000;
    mTargetVelocity.y = -0x8000;
    mTargetVelocity.z = 0;
    mAnimationSpeed = 0x1000;
    mPulseTimer = 0;
    mPulseScale = 0x1000;
    mPulseStep = 0x120;
    mMainTileContact.SetBoundsFromObject(this, &gKabochanTopBounds, &gKabochanUndersideBounds, &gKabochanSideBounds,
                                         NULL);
    mCollider.SetupCollider(this, &gKabochanColliderParams, 0);
    mCollider.AddToColliderList();
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    SetCurrentFunc(&Kabochan::AdvanceMoveUntilSideContact, 0);
    return 1;
}

u16 gKabochanTexPlttBase;

void SetKabochanTexPlttBase(ModelRenderAnimation *model, u32 materialIndex, s32 paletteIndex) {
    NNSG3dResMatData *matData = model->GetMatData(materialIndex);
    u16 paletteOffset = gKabochanPaletteOffsetByIndex[paletteIndex];
    matData->mTexPlttBase = paletteOffset + gKabochanTexPlttBase;
}

BOOL Kabochan::UpdatePulseAndScale() {
    if (mPulseTimer != 0) {
        UpdatePulse();
        UpdateScaleFromPulse();
    } else {
        mScale.x = 0x1200;
        mScale.y = 0x1200;
        mScale.z = 0x1200;
        mPulseStep = 0x120;
    }
    return TRUE;
}

void Kabochan::UpdateScaleFromPulse() {
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    s32 pulseScale = mPulseScale;
    if (pulseScale == 0x1000) {
        return;
    }
    mScale.x = MUL_FIXED12_ROUNDED(pulseScale, mScale.x);
    mScale.y = MUL_FIXED12_ROUNDED(pulseScale, mScale.y);
    mScale.z = MUL_FIXED12_ROUNDED(pulseScale, mScale.z);
}

void Kabochan::UpdatePulse() {
    s32 pulseScale = mPulseScale;
    mPulseTimer = mPulseTimer - 1;
    BOOL addsPulseStep = (mPulseTimer & 4) != 0;
    if (addsPulseStep != 0) {
        DecayPulseStep();
        pulseScale = pulseScale + mPulseStep;
    } else {
        DecayPulseStep();
        pulseScale = pulseScale - mPulseStep;
    }
    mPulseScale = pulseScale;
}

void Kabochan::DecayPulseStep() {
    if ((mPulseTimer & 7) == 0) {
        mPulseStep = mPulseStep - 0x30;
    }
}

BOOL Kabochan::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    UpdatePulseAndScale();
    return TRUE;
}

s32 Kabochan::DrawObject() {
    SetKabochanTexPlttBase(&mKabochanNsbmdAndNsbca, 0, 2 - mStompsRemaining);
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mKabochanNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mKabochanNsbmdAndNsbca.DrawWithScale(&mScale);
    return 1;
}

void Kabochan::NotifyEndRequested() {}

s32 Kabochan::Release() {
    return 1;
}

