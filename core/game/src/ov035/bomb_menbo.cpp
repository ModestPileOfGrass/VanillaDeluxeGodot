#include "ov035/bomb_menbo.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gBombMenboRecord = {{CreateBombMenbo, 0x51, 0x66}, LoadBombMenboFiles};
const ColliderParams gBombMenboColliderParams = {0, 0x6000, 0xa000, 0x6000, 5,
                                                 0, 0x93,   -2,     0,      ResolveEnemyOrPlayerContact};
const s32 gBombMenboInViewStartVelocityXByFacing[2] = {0x4000, -0x4000};
const s32 gBombMenboOutsideViewStartVelocityXByFacing[2] = {0x6000, -0x6000};
const TileBoundsRecord gBombMenboBoundsRecord = {0, 0x14000, 0x8000};

Process *CreateBombMenbo(void) {
    return new BombMenbo;
}

BOOL BombMenbo::SetCurrentFunc(BombMenboFn newFunc) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = FUNC_STEP_EXIT;
        (this->*mCurrentFunc)();
    }
    mCurrentFunc = newFunc;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    (this->*mCurrentFunc)();
    return TRUE;
}

BOOL BombMenbo::AdvanceCurrentFunc() {
    return (this->*mCurrentFunc)();
}

s32 BombMenbo::TryInitOnCreate() {
    if ((mCreationParam & 0x10) != 0) {
        if (CountByRegisteredId(this, 0x51) >= 2) {
            return FALSE;
        }
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mEndBoundsSize.mX = 0x300;
    mEndBoundsSize.mY = 0x20;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x18;
    mViewBoundsSize.mX = 0x30;
    mViewBoundsSize.mY = 0x30;
    mScale.x = 0xa3c;
    mScale.y = 0xa3c;
    mScale.z = 0xa3c;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mPos.y = gSurfaceHeights[gCurrentSlot];
    mCollider.SetupCollider(this, &gBombMenboColliderParams, 0);
    mCollider.AddToColliderList();
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mMainTileContact.SetBoundsFromObject(this, NULL, NULL, &gBombMenboBoundsRecord, NULL);
    mStompSoundId = 0x6f;
    mUnk_4b4 = 0;
    if ((mCreationParam & 1) != 0) {
        SetCurrentFunc(&BombMenbo::AdvanceCreateBakudanThenPickNextFunc);
    } else {
        SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
    }
    return TRUE;
}

BOOL BombMenbo::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_BOMB_MENBO_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_BOMB_MENBO_NSBCA);
    if (mBombMenboNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 BombMenbo::Release() {
    return TRUE;
}

void BombMenbo::NotifyEndRequested() {
    if (mBombMenboNsbmdAndNsbca.mAnimationIndex == 4) {
        gBombMenboAndWYouganActiveCount = 0;
    }
}

s32 BombMenbo::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mBombMenboNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    if (mIsOutsideEndBounds != 0) {
        mBombMenboNsbmdAndNsbca.mRenderObject.mFlag = mBombMenboNsbmdAndNsbca.mRenderObject.mFlag | 4;
    } else {
        mBombMenboNsbmdAndNsbca.mRenderObject.mFlag = mBombMenboNsbmdAndNsbca.mRenderObject.mFlag & ~4;
    }
    mBombMenboNsbmdAndNsbca.DrawWithScale(&mScale);
    mBombMenboNsbmdAndNsbca.TryGetNodePosition(1, &mNode1Position);
    mNode1Position -= mPos;
    return TRUE;
}

BOOL BombMenbo::AdvanceNormalState() {
    mPos.y = gSurfaceHeights[gCurrentSlot];
    AdvanceCurrentFunc();
    s32 offsetY = mNode1Position.y + 0x4000;
    mCollider.mParams.mOffsetX = mNode1Position.x;
    mCollider.mParams.mOffsetY = offsetY;
    if ((mCreationParam & 0x100) != 0) {
        RequestEndIfOutOfBounds(2);
    } else {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

BOOL BombMenbo::AdvanceMoveThenPickNextFunc() {
    s32 nearestOffsetX;
    s32 nearestOffsetY;
    SlotPlayer *nearestSlotObject;
    u32 isOutsideViewX = 0;
    nearestSlotObject = FindNearestSlotObjectAndOffsets(&nearestOffsetX, &nearestOffsetY);
    s8 ownerSlot = nearestSlotObject->mOwnerSlot;
    s32 viewLeft = gViewLeft[ownerSlot];
    if (mPos.x < viewLeft || viewLeft + gViewWidth[ownerSlot] < mPos.x) {
        isOutsideViewX = 1;
    }
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == FUNC_STEP_ENTER) {
        mBombMenboNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
        mBombMenboNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
        if (nearestOffsetY > 0) {
            mVelocity.x = gSignByDirection[mFacing] << 13;
            mSpeedPerCall = 0x80;
        } else if (isOutsideViewX != 0) {
            s32 baseVelocityX = gBombMenboOutsideViewStartVelocityXByFacing[mFacing];
            mVelocity.x = baseVelocityX + nearestSlotObject->mVelocity.x;
            mSpeedPerCall = 0x110;
        } else {
            s32 baseVelocityX = gBombMenboInViewStartVelocityXByFacing[mFacing];
            mVelocity.x = baseVelocityX + nearestSlotObject->mVelocity.x;
            mSpeedPerCall = ((((AdvanceRandomAndSetCaller() & 0x7fff) * 17) >> 15) << 4) + 0x100;
        }
        s32 absVelocityX = mVelocity.x;
        if (absVelocityX < 0) {
            absVelocityX = -absVelocityX;
        }
        if (absVelocityX > 0x6000) {
            mVelocity.x = gBombMenboOutsideViewStartVelocityXByFacing[mFacing];
        }
        mTargetVelocity.x = 0;
        mUnk_4b4 = 0;
        mHitSideContact = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (currentStep != FUNC_STEP_EXIT) {
        if (mPos.y == mPrevPos.y) {
            ApproachTargetVelocityX();
            mPos.x = mPos.x + mVelocity.x;
            if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
                mHitSideContact = 1;
                mVelocity.x = 0;
            }
        }
        mBombMenboNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mBombMenboNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0 && mVelocity.x == 0) {
            if (mHitSideContact != 0) {
                SetCurrentFunc(&BombMenbo::AdvanceFlipFacingYawThenEnterState);
            } else if (isOutsideViewX != 0) {
                if (mFacing != (u8) ((nearestOffsetX & 0x80000000) >> 31)) {
                    SetCurrentFunc(&BombMenbo::AdvanceFlipFacingYawThenEnterState);
                } else {
                    SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
                }
            } else if (gBombMenboAndWYouganActiveCount != 0) {
                SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
            } else {
                SetCurrentFunc(&BombMenbo::AdvanceCreateBakudanThenPickNextFunc);
            }
        }
    }
    return TRUE;
}

BOOL BombMenbo::AdvanceFlipFacingYawThenEnterState() {
    s32 nearestOffsetX;
    s32 nearestOffsetY;
    FindNearestSlotObjectAndOffsets(&nearestOffsetX, &nearestOffsetY);
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == FUNC_STEP_ENTER) {
        mBombMenboNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mFacing = mFacing ^ 1;
        mVelocity.x = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (currentStep != FUNC_STEP_EXIT) {
        mRotation.mAngleY = mRotation.mAngleY + gRotateYawPerCallByFacing[mFacing];
        if (mRotation.mAngleY == gFacingAngleY[mFacing]) {
            if (mHitSideContact != 0) {
                if (gBombMenboAndWYouganActiveCount != 0) {
                    SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
                } else {
                    SetCurrentFunc(&BombMenbo::AdvanceCreateBakudanThenPickNextFunc);
                }
                return TRUE;
            }
            if (nearestOffsetY <= 0 && mFacing != (u8) ((nearestOffsetX & 0x80000000) >> 31)) {
                SetCurrentFunc(&BombMenbo::AdvanceFlipFacingYawThenEnterState);
                return TRUE;
            }
            SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
            return TRUE;
        }
        mBombMenboNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL BombMenbo::AdvanceCreateBakudanThenPickNextFunc() {
    s32 nearestOffsetX;
    s32 nearestOffsetY;
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == FUNC_STEP_ENTER) {
        gBombMenboAndWYouganActiveCount = 1;
        mBombMenboNsbmdAndNsbca.StartAnimation(4, 0x40000000, 0x1000, 0);
        mBombMenboNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
        mTimer = 0x30;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (currentStep == FUNC_STEP_EXIT) {
        gBombMenboAndWYouganActiveCount = 0;
    } else {
        mBombMenboNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mBombMenboNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
            if ((mCreationParam & 1) != 0) {
                u8 timerValue = mTimer;
                if (timerValue != 0) {
                    mTimer = timerValue - 1;
                } else {
                    mTimer = 0x30;
                    mBombMenboNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
                }
            } else {
                u32 isOutsideViewX = 0;
                SlotPlayer *nearestSlotObject = FindNearestSlotObjectAndOffsets(&nearestOffsetX, &nearestOffsetY);
                s8 ownerSlot = nearestSlotObject->mOwnerSlot;
                s32 viewLeft = gViewLeft[ownerSlot];
                if (mPos.x < viewLeft || viewLeft + gViewWidth[ownerSlot] < mPos.x) {
                    isOutsideViewX = 1;
                }
                if (mHitSideContact != 0) {
                    SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
                } else {
                    u8 facingBit;
                    if (isOutsideViewX != 0) {
                        facingBit = (nearestOffsetX & 0x80000000) >> 31;
                    } else if (nearestOffsetY <= 0) {
                        facingBit = (nearestOffsetX & 0x80000000) >> 31;
                    } else {
                        facingBit = (((AdvanceRandomAndSetCaller() & 0x7fff) << 1) >> 15);
                    }
                    if (mFacing == facingBit) {
                        SetCurrentFunc(&BombMenbo::AdvanceMoveThenPickNextFunc);
                    } else {
                        SetCurrentFunc(&BombMenbo::AdvanceFlipFacingYawThenEnterState);
                    }
                }
            }
        } else if (mBombMenboNsbmdAndNsbca.mFrameIndexCounter.mFramePosition == 0x45000) {
            Vector spawnPos(mPos);
            spawnPos.y = spawnPos.y - 0x8000;
            CreateWithStartValues(PROCESS_KIND_BAKUDAN, 0, &spawnPos, NULL, NULL, NULL);
            mUnk_4b4 = mUnk_4b4 + 1;
        }
    }
    return TRUE;
}

SlotPlayer *BombMenbo::FindNearestSlotObjectAndOffsets(s32 *outOffsetX, s32 *outOffsetY) {
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    s32 posX = nearestSlotObject->mPos.x;
    s32 centerOffsetX = nearestSlotObject->mCenterOffset.x;
    s32 velocityX = nearestSlotObject->mVelocity.x;
    s32 centerXWithVelocity = posX + centerOffsetX;
    centerXWithVelocity = centerXWithVelocity + (velocityX << 6);
    if (outOffsetX != NULL) {
        *outOffsetX = centerXWithVelocity - mPos.x;
    }
    if (outOffsetY != NULL) {
        *outOffsetY = (nearestSlotObject->mPos.y + nearestSlotObject->mCenterOffset.y) - (mPos.y + mCenterOffset.y);
    }
    return nearestSlotObject;
}

BOOL LoadBombMenboFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOMB_MENBO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOMB_MENBO_NSBCA, 0);
    LoadBakudanFiles();
    return TRUE;
}

void BombMenbo::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        return;
    }
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 1) {
            SetOwnerSlot(reactiveObject->mOwnerSlot);
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
        }
    } else {
        reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void BombMenbo::ReactToStomp() {
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    mCollider.RemoveFromColliderList();
    CreateEmitters121And122At(centerPos);
    RequestEnd();
}

void BombMenbo::ReactToProjectile() {
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    mCollider.RemoveFromColliderList();
    CreateCoinAtCenter();
    AddScoreAtOffsetUnlessTwoSlots(1, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    CreateEmitters121And122At(centerPos);
    RequestEnd();
}

void BombMenbo::ReactToEnemyContact() {
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    mCollider.RemoveFromColliderList();
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    CreateEmitters121And122At(centerPos);
    RequestEnd();
}

void BombMenbo::ReactToPlayerAttack() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    mCollider.RemoveFromColliderList();
    if (slotPlayer->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_LIMIT) {
        slotPlayer->mAttackChainCount = slotPlayer->mAttackChainCount + 1;
    }
    if (slotPlayer->mAttackChainCount > SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        slotPlayer->mAttackChainCount = SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mAttackChainCount, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    CreateCoinAtCenter();
    CreateEmitters121And122At(centerPos);
    RequestEnd();
}

void BombMenbo::ReactToRecordedContact() {
    ReactToGiantContact();
}

void BombMenbo::ReactToGiantContact() {
    GetObjectBySlot(mOwnerSlot);
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    mCollider.RemoveFromColliderList();
    AddScoreAtOffsetUnlessTwoSlots(1, centerOffset->x, centerOffset->y, mOwnerSlot);
    AddGaugeValueClamped(mOwnerSlot, 10);
    StartSoundId(SE_PLY_STAR_ATTACK, &centerPos);
    CreateEmitters121And122At(centerPos);
    RequestEnd();
}

void BombMenbo::ReactToBlueShellSlide() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    mCollider.RemoveFromColliderList();
    if (slotPlayer->mBlueShellChainCount < SLOT_PLAYER_STATE_BLUE_SHELL_CHAIN_LIMIT) {
        slotPlayer->mBlueShellChainCount = slotPlayer->mBlueShellChainCount + 1;
    }
    if (slotPlayer->mBlueShellChainCount > SLOT_PLAYER_STATE_BLUE_SHELL_CHAIN_CLAMP) {
        slotPlayer->mBlueShellChainCount = SLOT_PLAYER_STATE_BLUE_SHELL_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mBlueShellChainCount, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    CreateCoinAtCenter();
    CreateEmitters121And122At(centerPos);
    RequestEnd();
}

BOOL BombMenbo::IsOutsideView() {
    BoundsRect endBoundsRect;
    endBoundsRect.mOffsetX = mBoundsOffset.mX << 12;
    endBoundsRect.mOffsetY = mBoundsOffset.mY << 12;
    endBoundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
    endBoundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
    mIsOutsideEndBounds = 0;
    if (IsBoundsOutsideView(&mPos, &endBoundsRect, gCurrentSlot) != 0) {
        mIsOutsideEndBounds = 1;
    }
    return FALSE;
}

s32 BombMenbo::ReactToHazard() {}
