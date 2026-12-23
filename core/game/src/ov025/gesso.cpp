#include "ov025/gesso.h"
#include "main/save_blocks.h"
#include "ov025/common.h"
#include "main/smoothed_value.h"
#include "autoload_2/process_create_delete.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gKindRecord143 = {{CreateGessoKind143, 0x8f, 0xa6}, LoadGessoFiles};
ProcessKindRecord gKindRecord144 = {{CreateGessoKind144, 0x90, 0xa7}, LoadGessoFiles};
ProcessKindRecord gGessoRecord = {{CreateGesso, 0x91, 0xa8}, LoadGessoFiles};
const TileBoundsRecord gGessoUndersideBounds = {0x0, 0x0, 0x8000};
const TileBoundsRecord gGessoTopBounds = {0x0, 0x0, -0x8000};
const TileBoundsRecord gGessoSideBounds = {0x0, 0x8000, 0x0};

const ColliderParams gGessoColliderParams = {0, 0, 0x8000, 0x8000, 4, 0, 0x83, 0xfffe, 0, ResolveGessoContact};
const s32 gGessoSegmentHalfWidths[] = {0x8000, 0x4000, 0x4000, 0x4000, 0x4000};
const s32 gGessoSegmentHalfHeights[] = {0x8000, 0x4000, 0x4000, 0x4000, 0x4000};

Process *CreateGessoKind143(void) {
    return new Gesso;
}

Process *CreateGessoKind144(void) {
    return new Gesso;
}

Process *CreateGesso(void) {
    return new Gesso;
}

void Gesso::UpdateVerticalVelocityToTarget() {
    s32 velocityY = mVelocity.y;
    s32 targetVelocityY = mTargetVelocity.y;
    if (velocityY < targetVelocityY) {
        velocityY = velocityY + mVerticalAcceleration;
        if (velocityY > targetVelocityY) {
            velocityY = targetVelocityY;
        }
    } else if (velocityY > targetVelocityY) {
        velocityY = velocityY - mVerticalAcceleration;
        if (velocityY < targetVelocityY) {
            velocityY = targetVelocityY;
        }
    }
    mVelocity.y = velocityY;
}

BOOL LoadGessoFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GESSO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GESSO_NSBCA, 0);
    return TRUE;
}

BOOL Gesso::TryCreateModelsOrLocateTexture() {
    for (s32 i = 0; i < mSegmentCount; i++) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_GESSO_NSBMD);
        NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_GESSO_NSBCA);
        if (mGessoNsbmdAndNsbca[i].TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL Gesso::SetCurrentFunc(GessoFn newFunc, s32 funcArgument) {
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

void Gesso::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Gesso::AdvanceGrowIn(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mGessoNsbmdAndNsbca[0].StartAnimation(1, 0x40000000, 0x800, 0);
        mScale.x = 0;
        mScale.y = 0;
        mScale.z = 0;
        mGrowScale = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((mFlagMask & gFlags) != 0) {
            if (mVisible == 0) {
                mVisible = 1;
                Vector centerPos(mPos.x + mCenterOffset.x, mPos.y + mCenterOffset.y, 0x200000);
                CreateEmitters118To120At(centerPos);
            }
            mGrowScale += 0x100;
            s32 scale = mGrowScale;
            if (scale >= 0x1000) {
                mGrowScale = 0x1000;
                scale = mGrowScale;
                mScale.x = scale;
                mScale.y = scale;
                mScale.z = scale;
                SetupAndAddColliders();
                SetCurrentFunc(&Gesso::AdvanceSink, 0);
                return TRUE;
            }
            mScale.x = scale;
            mScale.y = scale;
            mScale.z = scale;
        }
        mGessoNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gesso::AdvanceSink(s32 funcArgument) {
    Vector playerPos;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mGessoNsbmdAndNsbca[0].StartAnimation(1, 0x40000000, 0x800, 0);
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x800;
        mTargetVelocity.z = 0;
        mSinkTimer = 0x12;
        mTopContactBits = 0;
        mRiseTimer = 0x20;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mDetachTimer != 0) {
            mGessoNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
            return TRUE;
        }
        ApproachTargetVelocityX();
        UpdateVerticalVelocityToTarget();
        AdvancePosByVelocity();
        if (mMainTileContact.RefreshTopContactFlags(0) != 0) {
            if (mTopContactBits == 0) {
                mGessoNsbmdAndNsbca[0].StartAnimation(2, 0x40000000, 0x800, 0);
            }
        }
        mTopContactBits = mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK;
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mVelocity.x == 0 && mVelocity.y == -0x800) {
            if (mSinkTimer != 0) {
                mSinkTimer = mSinkTimer - 1;
            } else {
                if (mTopContactBits != 0) {
                    if (mRiseTimer != 0) {
                        mRiseTimer = mRiseTimer - 1;
                    }
                } else {
                    mRiseTimer = 0x20;
                }
                s32 verticalOffset;
                SlotPlayer *nearestPlayer = FindNearestSlotObject(NULL, &verticalOffset);
                {
                    Vector playerNodePos = GetSlotPlayerNodePosRaised(nearestPlayer);
                    playerPos.x = playerNodePos.x;
                    playerPos.y = playerNodePos.y;
                    playerPos.z = playerNodePos.z;
                }
                s32 verticalDistance = verticalOffset;
                if (verticalDistance < 0) {
                    verticalDistance = -verticalDistance;
                }
                if ((verticalDistance < 0x30 && mTopContactBits != 0 && mRiseTimer == 0) ||
                    mPos.y < playerPos.y + 0x10000) {
                    SetCurrentFunc(&Gesso::AdvanceRise, 0);
                    return TRUE;
                }
            }
        }
        mGessoNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gesso::AdvanceRise(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mRiseCount = mRiseCount + 1;
        mGessoNsbmdAndNsbca[0].StartAnimation(0, 0x40000000, 0x800, 0);
        u32 horizontalOffset;
        SlotPlayer *nearestPlayer = FindNearestSlotObject(&horizontalOffset, NULL);
        if ((mCreationParam & 1) != 0) {
            mFacing = nearestPlayer->mFacing;
        } else if (mRiseCount <= 2) {
            mFacing = (horizontalOffset & 0x80000000) >> 31;
        } else {
            mRiseCount = 0;
            mFacing = ((AdvanceRandomAndSetCaller() & 0x7fff) << 1) >> 15;
        }
        mTargetVelocity.x = gSignByDirection[mFacing] * 0x2400;
        mTargetVelocity.y = 0x2400;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mDetachTimer != 0) {
            mGessoNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
            return TRUE;
        }
        ApproachTargetVelocityX();
        UpdateVerticalVelocityToTarget();
        AdvancePosByVelocity();
        mMainTileContact.RefreshContactFlags(0);
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        s32 velocityY = mVelocity.y;
        if (velocityY <= 0 && mTargetVelocity.y == -0x800) {
            SetCurrentFunc(&Gesso::AdvanceSink, 0);
            return TRUE;
        }
        if (velocityY == 0x2400) {
            mTargetVelocity.x = 0;
            mTargetVelocity.y = -0x800;
            mTargetVelocity.z = 0;
        }
        mGessoNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Gesso::SetupAndAddColliders() {
    for (s32 i = 0; i < mSegmentCount; i++) {
        mColliderParams = gGessoColliderParams;
        mColliderParams.mHalfWidth = gGessoSegmentHalfWidths[i];
        mColliderParams.mHalfHeight = gGessoSegmentHalfHeights[i];
        if (i != 0) {
            mColliderParams.mCategory = 5;
            mColliderParams.mCategoryMask = mColliderParams.mCategoryMask | 0x10;
        }
        mSegmentColliders[i].SetupCollider(this, &mColliderParams, 0);
        mSegmentColliders[i].mUnk_9c = i;
        mSegmentColliders[i].AddToColliderList();
    }
}

void Gesso::InitSegmentsAndHistory() {
    mMainTileContact.SetBoundsFromObject(this, &gGessoTopBounds, &gGessoUndersideBounds, &gGessoSideBounds, NULL);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x6000;
    mCenterOffset.z = 0;
    mSpeedPerCall = 0x200;
    mVerticalAcceleration = 0x200;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = 0;
    mTargetVelocity.z = 0;
    for (s32 i = 0; i < GESSO_HISTORY_LENGTH; i++) {
        mPosHistory[i].x = mPos.x;
        mPosHistory[i].y = mPos.y;
        mPosHistory[i].z = mPos.z;
    }
    s32 k;
    s32 j;
    for (j = 0; j < GESSO_HISTORY_LENGTH; j++) {
        mAnimationIndexHistory[j] = 1;
        mFramePositionHistory[j] = 0;
    }
    for (k = 0; k < GESSO_HISTORY_LENGTH; k++) {
        mUnk_f60[k] = mRotation.mAngleZ;
    }
    if (mVisible != 0) {
        SetupAndAddColliders();
    }
    u8 savedSegmentCount;
    if (mKindNumber == PROCESS_KIND_GESSO) {
        savedSegmentCount = mSegmentCount;
        mSegmentCount = 5;
    }
    for (s32 i = 0; i < mSegmentCount; i++) {
        if (i != 0) {
            u8 startIndex = 0x28 - ((i - 1) << 3);
            mPositionHistoryIndices[i] = startIndex;
            mAnimationHistoryIndices[i] = startIndex;
            mUnk_1042[i] = startIndex;
        } else {
            mPositionHistoryIndices[i] = 0;
            mAnimationHistoryIndices[i] = 0;
            mUnk_1042[i] = 0;
        }
    }
    if (mKindNumber == PROCESS_KIND_GESSO) {
        mSegmentCount = savedSegmentCount;
    }
    mRiseCount = 0;
    mUnk_105a = 0;
    mAddSegmentTimer = 0x3f;
}

s32 Gesso::TryInitOnCreate() {
    s32 heapSize;
    if (mKindNumber == 0x8f) {
        mSegmentCount = 1;
        heapSize = 0x60;
    } else {
        mSegmentCount = 5;
        heapSize = 0xe0;
    }
    if (TryCreateFittedHeap(heapSize, gProcessHeap) == 0) {
        return FALSE;
    }
    if (mKindNumber == PROCESS_KIND_GESSO) {
        mSegmentCount = 3;
    }
    if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
        if ((gCreationFlagMask & gFlags) == 0) {
            mVisible = 0;
        }
    }
    InitSegmentsAndHistory();
    UpdateSegmentsAndHistory();
    if (mVisible != 0) {
        SetCurrentFunc(&Gesso::AdvanceSink, 0);
    } else {
        SetCurrentFunc(&Gesso::AdvanceGrowIn, 0);
    }
    return TRUE;
}

void Gesso::IncrementHistoryIndices() {
    for (s32 i = 0; i < mSegmentCount; i++) {
        mPositionHistoryIndices[i] = mPositionHistoryIndices[i] + 1;
        if (mPositionHistoryIndices[i] >= GESSO_HISTORY_LENGTH) {
            mPositionHistoryIndices[i] = 0;
        }
        mAnimationHistoryIndices[i] = mAnimationHistoryIndices[i] + 1;
        if (mAnimationHistoryIndices[i] >= GESSO_HISTORY_LENGTH) {
            mAnimationHistoryIndices[i] = 0;
        }
        mUnk_1042[i] = mUnk_1042[i] + 1;
        if (mUnk_1042[i] >= GESSO_HISTORY_LENGTH) {
            mUnk_1042[i] = 0;
        }
    }
}

void Gesso::RecordHeadAndPlaceSegments() {
    Vector *headEntry = &mPosHistory[mPositionHistoryIndices[0]];
    s32 offsetY;
    headEntry->x = mPos.x;
    headEntry->y = mPos.y;
    headEntry->z = mPos.z;
    mAnimationIndexHistory[mAnimationHistoryIndices[0]] = mGessoNsbmdAndNsbca[0].mAnimationIndex;
    mFramePositionHistory[mAnimationHistoryIndices[0]] = mGessoNsbmdAndNsbca[0].mFrameIndexCounter.mFramePosition;
    for (s32 i = 0; i < mSegmentCount; i++) {
        mSegmentColliders[i].ResetContactsKeepPrevBits();
        Vector *segmentEntry = &mPosHistory[mPositionHistoryIndices[i]];
        mSegmentPositions[i].x = segmentEntry->x;
        mSegmentPositions[i].y = segmentEntry->y;
        mSegmentPositions[i].z = segmentEntry->z;
        mSegmentAnimationIndices[i] = mAnimationIndexHistory[mAnimationHistoryIndices[i]];
        mSegmentFramePositions[i] = mFramePositionHistory[mAnimationHistoryIndices[i]];
        offsetY = mSegmentPositions[i].y - mSegmentPositions[0].y;
        mSegmentColliders[i].mParams.mOffsetX = mSegmentPositions[i].x - mSegmentPositions[0].x;
        mSegmentColliders[i].mParams.mOffsetY = offsetY;
        mGessoNsbmdAndNsbca[i].StartAnimation(mSegmentAnimationIndices[i], 0x40000000, 0x800, 0);
        mGessoNsbmdAndNsbca[i].mFrameIndexCounter.mFramePosition = mSegmentFramePositions[i];
    }
}

void Gesso::UpdateSegmentsAndHistory() {
    u8 savedSegmentCount;
    if (mKindNumber == PROCESS_KIND_GESSO) {
        savedSegmentCount = mSegmentCount;
        mSegmentCount = 5;
    }
    RecordHeadAndPlaceSegments();
    IncrementHistoryIndices();
    if (mKindNumber == PROCESS_KIND_GESSO) {
        mSegmentCount = savedSegmentCount;
    }
}

BOOL Gesso::AdvanceNormalState() {
    s32 childScale = 0x800;
    if (mVisible != 0) {
        s32 scaleY = mScale.y;
        mScale.y = (gCourseFrames & 0x20) != 0 ? scaleY + 0x20 : scaleY - 0x20;
        if (mKindNumber == PROCESS_KIND_GESSO) {
            if (mDetachTimer != 0) {
                mDetachTimer = mDetachTimer - 1;
                if (mDetachTimer == 0) {
                    mChildHandledBits = mRemovedSegmentBits;
                    mUnk_105a = 0;
                    mChildStartPos.x = mSegmentPositions[0].x;
                    mChildStartPos.y = mSegmentPositions[0].y;
                    mChildStartPos.z = mSegmentPositions[0].z;
                    for (s32 i = 1; i < 5; i++) {
                        if ((mChildHandledBits & (1 << i)) == 0) {
                            mUnk_105a++;
                        }
                        mSegmentColliders[i].RemoveFromColliderList();
                    }
                    mSegmentCount = 1;
                    mRemovedSegmentBits = 0;
                }
            } else {
                mAddSegmentTimer = mAddSegmentTimer - 1;
                if (mAddSegmentTimer == 0) {
                    mAddSegmentTimer = 0x80;
                    if (mSegmentCount == 5) {
                        mDetachTimer = 0x40;
                    } else {
                        mColliderParams = gGessoColliderParams;
                        mColliderParams.mHalfWidth = gGessoSegmentHalfWidths[mSegmentCount];
                        mColliderParams.mHalfHeight = gGessoSegmentHalfHeights[mSegmentCount];
                        mSegmentColliders[mSegmentCount].SetupCollider(this, &mColliderParams, 0);
                        mSegmentColliders[mSegmentCount].mUnk_9c = mSegmentCount;
                        mSegmentColliders[mSegmentCount].AddToColliderList();
                        mSegmentCount = mSegmentCount + 1;
                    }
                }
            }
            if (mUnk_105a != 0) {
                mUnk_105a = mUnk_105a - 1;
                for (s32 i = 1; i < 5; i++) {
                    if ((mChildHandledBits & (1 << i)) == 0) {
                        mChildHandledBits |= (u8) (1 << i);
                        CreateWithStartValues(PROCESS_KIND_GESSO_CHILD, (i - 1) | 0xff0, &mChildStartPos, NULL,
                                              &childScale, NULL);
                    }
                }
            }
        }
    }
    AdvanceCurrentFunc(0);
    UpdateSegmentsAndHistory();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Gesso::DrawObject() {
    Vector segmentPos;
    Vector drawScale;
    Rotation segmentRotation;
    for (s32 i = 0; i < mSegmentCount; i++) {
        if ((mRemovedSegmentBits & (1 << i)) == 0) {
            segmentPos.x = mSegmentPositions[i].x;
            segmentPos.y = mSegmentPositions[i].y;
            segmentPos.z = mSegmentPositions[i].z;
            segmentRotation.mAngleX = mRotation.mAngleX;
            segmentRotation.mAngleY = mRotation.mAngleY;
            segmentRotation.mAngleZ = mRotation.mAngleZ;
            CallWrapPositionFunc(&segmentPos, &segmentRotation, 1);
            WriteTranslationMatrix(&gScratchMatrix, segmentPos.x, segmentPos.y, segmentPos.z);
            ConcatRotationsYXZ(&gScratchMatrix, segmentRotation.mAngleX, segmentRotation.mAngleY,
                               segmentRotation.mAngleZ);
            mGessoNsbmdAndNsbca[i].mDrawMatrix = gScratchMatrix;
            if (i == 0) {
                RefreshDrawScale();
                drawScale.x = mDrawScale.x;
                drawScale.y = mDrawScale.y;
                drawScale.z = mDrawScale.z;
            } else {
                drawScale.SetComponents(mScale.x >> 1, mScale.y >> 1, mScale.z >> 1);
            }
            if (mDetachTimer != 0) {
                NNS_G3dMdlSetMdlPolygonModeAll(mGessoNsbmdAndNsbca[i].mModelResource, 2);
                mGessoNsbmdAndNsbca[i].DrawWithScale(&drawScale);
                NNS_G3dMdlSetMdlPolygonModeAll(mGessoNsbmdAndNsbca[i].mModelResource, 0);
            } else {
                mGessoNsbmdAndNsbca[i].DrawWithScale(&drawScale);
            }
        }
    }
    return TRUE;
}

void Gesso::NotifyEndRequested() {}

s32 Gesso::Release() {
    for (s32 i = 0; i < mSegmentCount; i++) {
        mSegmentColliders[i].RemoveFromColliderList();
    }
    return TRUE;
}

void ResolveGessoContact(Collider *gessoCollider, Collider *otherCollider) {
    Gesso *gesso = (Gesso *) gessoCollider->mOwner;
    SlotPlayer *other = (SlotPlayer *) otherCollider->mOwner;
    u8 segmentIndex = gessoCollider->mUnk_9c;
    gessoCollider->mDisabledBits = gessoCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
    if (other->mGroup == 1) {
        if (IsColliderOffViewTop(gesso->mPos.y, gessoCollider, other->mOwnerSlot) != 0) {
            return;
        }
        BOOL isGiant = other->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
        if (isGiant != 0) {
            if (gesso->TryRequestGiantContact(other) != 0) {
                gesso->mContactSegmentIndex = segmentIndex;
                return;
            }
        }
        BOOL isInvincible = gInvincibleTimers[other->mOwnerSlot] != 0;
        if (isInvincible) {
            if (gesso->TryRequestPlayerAttack(other) != 0) {
                gesso->mContactSegmentIndex = segmentIndex;
                return;
            }
        }
        if (GetBlueShellSlideKind(other) == 2) {
            if (gesso->TryRequestBlueShellSlide(other) != 0) {
                gesso->mContactSegmentIndex = segmentIndex;
                return;
            }
        } else if (GetBlueShellSlideKind(other) == 1) {
            return;
        }
        if (otherCollider->mParams.mCategory == 1) {
            gesso->mContactSegmentIndex = segmentIndex;
            return;
        }
        other->TryTakeDamage(gesso, 0, 0x4000, 0);
    } else if (other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if (otherCollider->mParams.mSecondCategory == COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING) {
            gesso->mContactSegmentIndex = segmentIndex;
        }
    } else {
        if (otherCollider->mParams.mSecondCategory == 1) {
            gesso->mContactSegmentIndex = segmentIndex;
        }
    }
}

void Gesso::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                u8 unreadStoredByte) {
    for (s32 i = 0; i < mSegmentCount; i++) {
        mSegmentColliders[i].RemoveFromColliderList();
    }
    ReactiveObject::StartDefeatedFlight(0, verticalVelocity, verticalAcceleration, unreadStoredByte);
    mDetachTimer = 0;
    mTargetVelocity.y = -0x4000;
    mVerticalAcceleration = -0x300;
    mRotation.mAngleY = 0;
    mRotation.mAngleX = -ANGLE_HALF_TURN;
}

void Gesso::StartDefeatedFlightWithSound(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration) {
    StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, 0);
    StartSoundId(SE_PLY_STAR_ATTACK, &mPos);
}

void Gesso::ReactToEnemyContact() {
    u8 segmentIndex = mContactSegmentIndex;
    if (segmentIndex != 0) {
        mSegmentColliders[segmentIndex].RemoveFromColliderList();
        mRemovedSegmentBits = mRemovedSegmentBits | (u8) (1 << mContactSegmentIndex);
        CreateEmitters121And122At(mSegmentPositions[mContactSegmentIndex]);
        StartSoundId(SE_EMY_KAME_KERU, &mSegmentPositions[mContactSegmentIndex]);
    } else {
        ReactiveObject::ReactToEnemyContact();
    }
}

void Gesso::ReactToPlayerAttack() {
    u8 segmentIndex = mContactSegmentIndex;
    if (segmentIndex != 0) {
        mSegmentColliders[segmentIndex].RemoveFromColliderList();
        mRemovedSegmentBits = mRemovedSegmentBits | (u8) (1 << mContactSegmentIndex);
        CreateEmitters121And122At(mSegmentPositions[mContactSegmentIndex]);
        StartSoundId(SE_EMY_KAME_KERU, &mSegmentPositions[mContactSegmentIndex]);
    } else {
        ReactiveObject::ReactToPlayerAttack();
    }
}

void Gesso::ReactToProjectile() {
    u8 segmentIndex = mContactSegmentIndex;
    if (segmentIndex != 0) {
        Vector *segmentEntry = &mSegmentPositions[segmentIndex];
        Vector coinPos;
        coinPos.x = segmentEntry->x;
        coinPos.y = segmentEntry->y;
        coinPos.z = segmentEntry->z;
        ReactiveObject *coin =
            (ReactiveObject *) CreateWithStartValues(PROCESS_KIND_COIN, 5, &coinPos, NULL, NULL, NULL);
        if (coin != NULL) {
            coin->mPos.x = coin->mPos.x - 0x8000;
        }
        mSegmentColliders[mContactSegmentIndex].RemoveFromColliderList();
        mRemovedSegmentBits = mRemovedSegmentBits | (u8) (1 << mContactSegmentIndex);
        CreateEmitters121And122At(mSegmentPositions[mContactSegmentIndex]);
        StartSoundId(SE_EMY_KAME_KERU, &mSegmentPositions[mContactSegmentIndex]);
    } else {
        ReactiveObject::ReactToProjectile();
    }
}

void Gesso::ReactToGiantContact() {
    u8 segmentIndex = mContactSegmentIndex;
    if (segmentIndex != 0) {
        mSegmentColliders[segmentIndex].RemoveFromColliderList();
        mRemovedSegmentBits = mRemovedSegmentBits | (u8) (1 << mContactSegmentIndex);
        CreateEmitters121And122At(mSegmentPositions[mContactSegmentIndex]);
        StartSoundId(SE_EMY_KAME_KERU, &mSegmentPositions[mContactSegmentIndex]);
    } else {
        ReactiveObject::ReactToGiantContact();
    }
}

void Gesso::ReactToRecordedContact() {
    u8 segmentIndex = mContactSegmentIndex;
    if (segmentIndex != 0) {
        mSegmentColliders[segmentIndex].RemoveFromColliderList();
        mRemovedSegmentBits = mRemovedSegmentBits | (u8) (1 << mContactSegmentIndex);
        CreateEmitters121And122At(mSegmentPositions[mContactSegmentIndex]);
        StartSoundId(SE_EMY_KAME_KERU, &mSegmentPositions[mContactSegmentIndex]);
    } else {
        ReactiveObject::ReactToRecordedContact();
    }
}

BOOL Gesso::AdvanceDefeatedFlightState() {
    AdvanceVelocityY();
    AdvancePositionByAngle();
    UpdateSegmentsAndHistory();
    RefreshFallSlowdownAndAddRipple(-0x300);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Gesso::ReactToHazard() {}

