#include "ov034/net_nokonoko.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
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
#include "main/sound_requests.h"
#include "ov034/common.h"
#include "ov000/reactive_object.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

const TileBoundsRecord gNetNokonokoUndersideBounds = {0, 0, 0xc000};
u16 gNetNokonokoTexPlttBase;
const TileBoundsRecord gNetNokonokoTopBounds = {0, 0, 0};
ProcessKindRecord gNetNokonokoRecord = {{CreateNetNokonoko, 0x60, 0xf4}, LoadNetNokonokoFiles};
const TileBoundsRecord gNetNokonokoSideBounds = {0, 0x3000, 0x6000};

const ColliderParams gNetNokonokoColliderParams = {0, 0xb000, 0x8000, 0xb000, 4,
                                                   0, 0x93,   0xfffe, 0,      ResolveNetNokonokoContact};

const s16 gNetNokonokoVelocityByFacing[2] = {0x800, -0x800};

const s16 gAngleYByDepthIndex[2] = {-0x8000, 0};

const s16 gNetNokonokoFastVelocityByFacing[2] = {0xc00, -0xc00};

Process *CreateNetNokonoko(void) {
    return new NetNokonoko;
}

void LoadNetNokonokoNsbmdAndTexPlttBase(void) {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMat *materialSet;
    NNSG3dResMatData *materialData;
    void *modelFileData = AcquireHeapFileInActiveSlots(FILE_ENEMY_NET_NOKONOKO_NSBMD, 0);
    if (modelFileData == NULL) {
        return;
    }
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFileData);
    NNSG3dResDictEntryHeader *modelDictEntry =
        PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, modelDictEntry->mUnk_04);
    materialSet = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    NNSG3dResDictEntryHeader *materialDictEntry =
        PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
    materialData = PTR_AT(NNSG3dResMatData, materialSet, materialDictEntry->mUnk_04);
    gNetNokonokoTexPlttBase = materialData->mTexPlttBase;
}

BOOL LoadNetNokonokoFiles(void) {
    LoadNetNokonokoNsbmdAndTexPlttBase();
    AcquireHeapFileInActiveSlots(FILE_ENEMY_NET_NOKONOKO_NSBCA, 0);
    return TRUE;
}

BOOL NetNokonoko::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_NET_NOKONOKO_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_NET_NOKONOKO_NSBCA);
    if (mNetNokonokoNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL NetNokonoko::SetCurrentFunc(NetNokonokoFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void NetNokonoko::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL NetNokonoko::AdvanceMoveAlongXUntilNoFlaggedTile(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mIsMovingAlongY = 0;
        if ((mCreationParam & 0x1000) != 0) {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(1, 0, 0x1200, 0);
            mVelocity.x = gNetNokonokoFastVelocityByFacing[mFacing];
        } else {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(1, 0, 0xc00, 0);
            mVelocity.x = gNetNokonokoVelocityByFacing[mFacing];
        }
        mCollider.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
        mPos.z = gDepthPosZByIndex[mDepthIndex];
        mTravelledDistanceX = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvancePosByVelocity();
        s32 absTravelledX = mTravelledDistanceX;
        if (absTravelledX < 0) {
            absTravelledX = -absTravelledX;
        }
        if (absTravelledX < 0x8000) {
            mTravelledDistanceX = mTravelledDistanceX + (mPos.x - mPrevPos.x);
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            mTravelledDistanceX = 0;
            mFacing = mFacing ^ 1;
            mVelocity.x = -mVelocity.x;
        } else {
            s32 absTravelledXRecheck = mTravelledDistanceX;
            if (absTravelledXRecheck < 0) {
                absTravelledXRecheck = -absTravelledXRecheck;
            }
            if (absTravelledXRecheck >= 0x8000) {
                if (GetFlaggedTileValueAtBounds(&gNetNokonokoSideBounds) == 0) {
                    mPos.x = mPrevPos.x;
                    SetCurrentFunc(&NetNokonoko::AdvanceRotateToOtherDepth, 0);
                    return TRUE;
                }
            }
        }
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL NetNokonoko::AdvanceMoveAlongYUntilNoFlaggedTile(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mIsMovingAlongY = 1;
        if ((mCreationParam & 0x1000) != 0) {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(0, 0, 0x1800, 0);
            mVelocity.y = gNetNokonokoFastVelocityByFacing[mFacing];
        } else {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(0, 0, 0x1200, 0);
            mVelocity.y = gNetNokonokoVelocityByFacing[mFacing];
        }
        mCollider.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
        mPos.z = gDepthPosZByIndex[mDepthIndex];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvancePosByVelocity();
        if (mMainTileContact.RefreshContactFlags(0) != 0) {
            mFacing = mFacing ^ 1;
            mPos.y = mPrevPos.y;
            mVelocity.y = -mVelocity.y;
        } else if (GetFlaggedTileValueAtBounds(&gNetNokonokoTopBounds) == 0) {
            mPos.y = mPrevPos.y;
            if (mFacing != FACING_RIGHT) {
                mFacing = mFacing ^ 1;
                mVelocity.y = -mVelocity.y;
            }
        } else if (GetFlaggedTileValueAtBounds(&gNetNokonokoUndersideBounds) == 0) {
            SetCurrentFunc(&NetNokonoko::AdvanceFlipFacingAndAnimate, 0);
            return TRUE;
        }
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL NetNokonoko::AdvanceRotateToOtherDepth(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if ((mCreationParam & 0x1000) != 0) {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(1, 0, 0x1800, 0);
        } else {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(1, 0, 0x1200, 0);
        }
        mVelocity.x = 0;
        mFacing = mFacing ^ 1;
        mDepthIndex = mDepthIndex ^ 1;
        mCollider.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 rotationStep = gSignByDirection[mDepthIndex] * gRotateYawPerCallByFacing[mFacing];
        if ((mCreationParam & 0x1000) != 0) {
            rotationStep = rotationStep << 1;
        }
        mRotation.mAngleY = mRotation.mAngleY + rotationStep;
        if (mRotation.mAngleY == gAngleYByDepthIndex[mDepthIndex]) {
            if (mIsMovingAlongY == 0) {
                SetCurrentFunc(&NetNokonoko::AdvanceMoveAlongXUntilNoFlaggedTile, 0);
            } else {
                SetCurrentFunc(&NetNokonoko::AdvanceMoveAlongYUntilNoFlaggedTile, 0);
            }
            return TRUE;
        }
        s32 yaw = mRotation.mAngleY;
        if (yaw == 0x4000 || yaw == -0x4000) {
            mPos.z = gDepthPosZByIndex[mDepthIndex];
        }
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL NetNokonoko::AdvanceFlipFacingAndAnimate(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if ((mCreationParam & 0x1000) != 0) {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(2, 0x40000000, 0x1800, 0);
        } else {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(2, 0x40000000, 0x1200, 0);
        }
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
        mVelocity.x = 0;
        mFacing = mFacing ^ 1;
        mDepthIndex = mDepthIndex ^ 1;
        mCollider.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
        mJumpStartY = mPos.y;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.mFramePosition >= 0xf000) {
            SetCurrentFunc(&NetNokonoko::AdvanceJumpRotateYawAndLand, 0);
            return TRUE;
        }
    }
    return TRUE;
}

BOOL NetNokonoko::AdvanceJumpRotateYawAndLand(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if ((mCreationParam & 0x1000) != 0) {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(3, 0x40000000, 0x1800, 0);
        } else {
            mNetNokonokoNsbmdAndNsbca.StartAnimation(3, 0x40000000, 0x1200, 0);
        }
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
        mVelocity.y = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 rotationStep = gSignByDirection[mDepthIndex] * gRotateYawPerCallByFacing[mFacing];
        if (mRotation.mAngleY != gAngleYByDepthIndex[mDepthIndex]) {
            if ((mCreationParam & 0x1000) != 0) {
                rotationStep = rotationStep << 1;
            }
            mRotation.mAngleY += rotationStep;
            s32 yaw = mRotation.mAngleY;
            if (yaw == 0x4000 || yaw == -0x4000) {
                mPos.z = gDepthPosZByIndex[mDepthIndex];
            }
        }
        AdvanceVelocityY();
        AdvancePosByVelocity();
        s32 startHeight = mJumpStartY;
        if (mPos.y < startHeight) {
            mPos.y = startHeight;
            mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
            if (mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.mFramePosition >= 0xd000) {
                SetCurrentFunc(&NetNokonoko::AdvanceMoveAlongYUntilNoFlaggedTile, 0);
                return TRUE;
            }
        }
    }
    return TRUE;
}

s32 NetNokonoko::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    mStompSoundId = 0x6f;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mMainTileContact.SetBoundsFromObject(this, &gNetNokonokoTopBounds, &gNetNokonokoUndersideBounds,
                                         &gNetNokonokoSideBounds, NULL);
    mCollider.SetupCollider(this, &gNetNokonokoColliderParams, 0);
    mCollider.AddToColliderList();
    mStompReachIndex = 4;
    mTravelledDistanceX = 0x10000;
    mIsMovingAlongY = (mCreationParam & 0x10) >> 4;
    mDepthIndex = (mCreationParam & 0x100) >> 8;
    mRotation.mAngleY = gAngleYByDepthIndex[mDepthIndex];
    if (mIsMovingAlongY == 0) {
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        SetCurrentFunc(&NetNokonoko::AdvanceMoveAlongXUntilNoFlaggedTile, 0);
    } else {
        mFacing = GetNearestVerticalSignBit(this, &mPos);
        SetCurrentFunc(&NetNokonoko::AdvanceMoveAlongYUntilNoFlaggedTile, 0);
    }
    return TRUE;
}

BOOL NetNokonoko::AdvanceNormalState() {
    if (gIsKaitenWakuTriggered != 0) {
        mNetNokonokoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        RequestEndIfOutOfBounds(0);
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void NetNokonoko::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                      u8 unreadValue) {
    mTargetVelocity.y = -0x4000;
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadValue);
    mRotation.mAngleY = 0;
    if (mDepthIndex != 0) {
        mPos.z = -0x100000;
    } else {
        mPos.z = 0x180000;
    }
}

void NetNokonoko::ReactToStomp() {
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    StartDefeatedFlight(0, 0, -0x300, 0);
}

void NetNokonoko::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    s32 firstHalfOverlapColumn = collider->mHalfOverlapColumns[0];
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 1) {
            SetOwnerSlot(reactiveObject->mOwnerSlot);
            mContactSide = (firstHalfOverlapColumn & 0x80000000) >> 31;
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
        }
    } else {
        reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

s32 NetNokonoko::DrawObject() {
    SetNetNokonokoTexPlttBase(&mNetNokonokoNsbmdAndNsbca, 0, mCreationParam & 1);
    SetNetNokonokoTexPlttBase(&mNetNokonokoNsbmdAndNsbca, 1, mCreationParam & 1);
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    RefreshDrawScale();
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0x8000, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -0x8000, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mNetNokonokoNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mNetNokonokoNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    return TRUE;
}

void NetNokonoko::NotifyEndRequested() {}

s32 NetNokonoko::Release() {
    return TRUE;
}

const u16 gNetNokonokoPaletteOffsetByIndex[2] = {0, 2};

s32 NetNokonoko::ReactToHazard() {
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mCollider.RemoveFromColliderList();
    mFacing = mHazardSide;
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

s32 NetNokonoko::GetFlaggedTileValueAtBounds(const TileBoundsRecord *tileBounds) {
    u32 facing = mFacing;
    s32 directionSign = gSignByDirection[facing ^ 1];
    s32 tilePosX = tileBounds->mFirst * directionSign + mPos.x;
    s32 tilePosY;
    if (facing != 0) {
        tilePosX = tilePosX - 0x1000;
    }
    tilePosY = (s64) (mPos.y + tileBounds->mSecond);
    tilePosY = tilePosY + 0x1000;
    u32 tileValue = GetTileValueAtFixedPos(tilePosX, tilePosY);
    if (tileValue & 0x4000000) {
        if (tileValue >= 0x4000002) {
            return tileValue;
        }
    }
    return 0;
}

void SetNetNokonokoTexPlttBase(ModelRenderAnimation *model, u32 materialIndex, u32 paletteIndex) {
    NNSG3dResMatData *matData = model->GetMatData(materialIndex);
    u16 paletteOffset = gNetNokonokoPaletteOffsetByIndex[paletteIndex];
    u16 texPlttBase = gNetNokonokoTexPlttBase;
    matData->mTexPlttBase = paletteOffset + texPlttBase;
}

void ResolveNetNokonokoContact(Collider *ownCollider, Collider *otherCollider) {
    ReactiveObject *ownObject = (ReactiveObject *) ownCollider->mOwner;
    WorldObject *otherObject = otherCollider->mOwner;
    PlaneVector *ownBoxCenter = &ownCollider->mBoxCenter;
    PlaneVector *otherBoxCenter = &otherCollider->mBoxCenter;
    ownObject->mOwnContactPoint.mX = ownBoxCenter->mX;
    ownObject->mOwnContactPoint.mY = ownBoxCenter->mY;
    ownObject->mOtherContactPoint.mX = otherBoxCenter->mX;
    ownObject->mOtherContactPoint.mY = otherBoxCenter->mY;
    if (otherObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if ((u16) (ownCollider->mContactSecondCategoryBits & COLLIDER_NONZERO_SECOND_CATEGORY_BITS)) {
            ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
            return;
        }
        ownObject->ResolveEnemyContact(ownCollider, (ReactiveObject *) otherObject);
        return;
    }
    if (otherObject->mGroup != 1) {
        return;
    }
    SlotPlayer *player = (SlotPlayer *) otherObject;
    if (IsColliderOffViewTop(ownObject->mPos.y, ownCollider, otherObject->mOwnerSlot)) {
        return;
    }
    if (ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] != 0) {
        return;
    }
    ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] = 5;
    if (otherCollider->mParams.mSecondCategory != COLLIDER_SECOND_CATEGORY_NET_ATTACK) {
        u8 depthFilter = ownCollider->mDepthFilter;
        BOOL isHalfTurnAtZeroDepthFilter = FALSE;
        if (depthFilter == 0) {
            BOOL isRotationHalfTurn = player->mRotationAngle == ANGLE_HALF_TURN;
            if (isRotationHalfTurn != 0) {
                isHalfTurnAtZeroDepthFilter = TRUE;
            }
        }
        if (!isHalfTurnAtZeroDepthFilter) {
            if (depthFilter != 1) {
                return;
            }
            BOOL isRotationZero = player->mRotationAngle == 0;
            if (isRotationZero == 0) {
                return;
            }
        }
    }
    if (ownObject->TryClaimContactFromPlayer(ownCollider, otherCollider)) {
        ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        return;
    }
    if ((u16) (otherCollider->mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND)) {
        return;
    }
    ownObject->ResolveContactWithPlayer(ownCollider, player);
}
