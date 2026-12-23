#include "coop.h"  // PORT: coop
#include "ov040/koopa_key.h"
#include "main/save_blocks.h"
#include "ov049/plain_ride_height_mushroom.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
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
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov040/position_marker.h"
#include "autoload_3/scratch_matrix.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/smoothed_value.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov040/peach_and_sign.h"
#include "heap_block_free_and_resize.h"
#include "ov000/course_scene.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Frames mStepTimer counts after the end flag is seen, before the zoom, and before the placement.
#define KOOPA_KEY_START_DELAY_FRAMES 68
#define KOOPA_KEY_ZOOM_DELAY_FRAMES 31
#define KOOPA_KEY_PLACEMENT_DELAY_FRAMES 90

const TileBoundsRecord gKoopaKeySideBounds = {0, 0xc000, 0x8000};
KoopaKeyFn gKoopaKeyDefaultFuncEntry = &KoopaKey::AdvancePathToMarkerThenDrop;
const TileBoundsRecord gKoopaKeyTopBounds = {0, 0, 0};
KoopaKeyFn gKoopaKeyFirstStepFuncEntry = &KoopaKey::AdvanceFirstStepOnly;
KoopaKeyFn gKoopaKeyCarriedFuncEntry = &KoopaKey::AdvanceCarriedState;
const ColliderParams gKoopaKeyColliderParams = {0, 0x12000, 0xc000, 0x12000, 6, 0, 3, 0xfffe, 0, NULL};

inline ModelObject::~ModelObject() {}

ProcessKindRecord gKoopaKeyRecord = {{CreateKoopaKey, 0x5d, 0x79}, LoadKoopaKeyNsbmd};

const s32 gNoMarkerPositionsByIndex[8][3] = {{0x2e8000, 0xffe30000, 0},
                                             {0x388000, 0xfff20000, 0},
                                             {0x208000, 0xffe20000, 0},
                                             {0x278000, 0xffe30000, 0},
                                             {0x2f8000, 0xffe80000, 0},
                                             {0, 0, 0},
                                             {0, 0, 0},
                                             {0, 0, 0}};

Process *CreateKoopaKey(void) {
    return new KoopaKey();
}

BOOL LoadKoopaKeyNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_KEY_NSBMD, 0);
    return TRUE;
}

BOOL KoopaKey::SetCurrentFunc(KoopaKeyFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void KoopaKey::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == 0) {
        SetCurrentFunc(&gKoopaKeyDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

s32 KoopaKey::ReactToHazard() {
    mVelocity.y = 0x2000;
}

BOOL KoopaKey::EnterCarriedStateOnContact() {
    if ((u16) (mCollider.mContactCategoryBits & 1) != 0) {
        gSharedSlotIndex = mCollider.mContactSlot;
        mCollider.RemoveFromColliderList();
        SetCurrentFunc(&gKoopaKeyCarriedFuncEntry);
        SlotPlayer *slotPlayer;
        if (coop_rules_slots() == 1 && !coop_campaign()) {  // PORT: coop, the one who touched it
            slotPlayer = GetCurrentSlotObject();
        } else {
            slotPlayer = GetObjectBySlot(gSharedSlotIndex);
        }
        StartSoundId(SE_OBJ_KEY_APP, &mPos);
        slotPlayer->mStatusFlags = slotPlayer->mStatusFlags | PLAYER_FLAG_START_BOSS_KEY_GET;
        Vector moveTargetPos(mPos);
        SetMoveTargetPosFromVector(&moveTargetPos);
    }
    return FALSE;
}

void KoopaKey::CreateTrackedEmitterPair() {
    mPairEmitterFirst = KeepOrAddEmitterEntry(mPairEmitterFirst, 0xcd, mPos, NULL, NULL, NULL, NULL);
    mPairEmitterSecond = KeepOrAddEmitterEntry(mPairEmitterSecond, 0xce, mPos, NULL, NULL, NULL, NULL);
}

void KoopaKey::CreateTrackedEmitter() {
    mSingleEmitter = KeepOrAddEmitterEntry(mSingleEmitter, 0xcc, mPos, NULL, NULL, NULL, NULL);
}

BOOL KoopaKey::AdvancePathToMarkerThenDrop() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVerticalAcceleration = -0x300;
        u32 fallbackIndex = mParamIndex;
        if (fallbackIndex >= 8) {
            fallbackIndex = 0;
        }
        mMoveSpeed = 0;
        PositionMarker *marker = (PositionMarker *) FindNextObjectOfKind(PROCESS_KIND_POSITION_MARKER, NULL);
        mPathTargetPos.x = gNoMarkerPositionsByIndex[fallbackIndex][0];
        mPathTargetPos.y = gNoMarkerPositionsByIndex[fallbackIndex][1];
        mPathTargetPos.z = gNoMarkerPositionsByIndex[fallbackIndex][2];
        if (marker != NULL) {
            Vec3 *x = &marker->mPos;
            mPathTargetPos.x = x->x;
            mPathTargetPos.y = x->y;
            mPathTargetPos.z = x->z;
            mPathTargetPos.y = mPathTargetPos.y - 0x10000;
            mPathTargetPos.x = mPathTargetPos.x - 0x8000;
        }
        mPath.StartPath(&mPathTargetPos, &mPos, 0x50000, 0x28);
        mPathTargetPos.x = mPathTargetPos.x + 0x10000;
        mPairEmitterFirst = 0;
        mPairEmitterSecond = 0;
        mSingleEmitter = 0;
        CreateTrackedEmitterPair();
        CreateTrackedEmitter();
        StartSoundId(SE_OBJ_KEY_APP, &mPos);
    } else if (step != FUNC_STEP_EXIT) {
        if (step == 1) {
            if (mPath.AdvancePath(&mPos) != 0) {
                mVelocity.x = 0;
                mMoveSpeed = 0;
                mCollider.AddToColliderList();
                mCurrentFuncStep = mCurrentFuncStep + 1;
                mVelocity.y = 0x2000;
                mUnk_4a8.x = mPos.x;
                mUnk_4a8.y = mPos.y;
                mUnk_4a8.z = mPos.z;
                StartSoundId(SE_OBJ_KEY_DROP, &mPos);
            }
            mRotation.mAngleY = mRotation.mAngleY + 0x800;
            CreateTrackedEmitter();
            CreateTrackedEmitterPair();
        } else if (step == 2) {
            EnterCarriedStateOnContact();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                if (mVelocity.y < 0) {
                    mVelocity.y = -mVelocity.y;
                    if (mVelocity.y <= 0x300) {
                        mVelocity.y = 0;
                        mVelocity.x = 0;
                    }
                    mVelocity.y = mVelocity.y >> 1;
                    if (mVelocity.y > 0) {
                        StartSoundId(SE_OBJ_KEY_DROP, &mPos);
                    }
                }
            }
            mRotation.mAngleY = mRotation.mAngleY + 0x800;
            CreateTrackedEmitterPair();
            if (mVelocity.y != 0) {
                CreateTrackedEmitter();
            }
        } else {
            EnterCarriedStateOnContact();
            mRotation.mAngleY = mRotation.mAngleY + 0x800;
            CreateTrackedEmitterPair();
        }
    }
    return TRUE;
}

BOOL KoopaKey::AdvanceBreakTilesDownUntilCount(u32 countLimit) {
    gTileMapView->WriteTileValueFromTable(mBreakPos.x >> 12, -mBreakPos.y >> 12, 0, 0);
    AddBreakTransientAndScore(mBreakPos.x, mBreakPos.y, 2, 1, 0, 3, 7);
    Vector breakPos(mBreakPos);
    breakPos.z = mPos.z;
    CreateEmitters121And122At(breakPos);
    mBreakPos.y = mBreakPos.y - 0x10000;
    mBreakCount = mBreakCount + 1;
    if (mBreakCount >= countLimit) {
        return TRUE;
    }
    return FALSE;
}

BOOL KoopaKey::AdvanceCarriedState() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mStepTimer = 80;
        mRotation.mAngleY = 0;
        mCarriedState = KOOPA_KEY_CARRIED_BRANCH_ON_END_FLAG;
        mUnk_51c = 0;
        StartZoomChange(0xc00, 30, 0, 0);
    } else if (step != FUNC_STEP_EXIT) {
        if (GetObjectBySlot(gSharedSlotIndex)->mActionsBlocked != 0) {
            mVisible = 0;
        }
        switch (mCarriedState) {
            case KOOPA_KEY_CARRIED_BRANCH_ON_END_FLAG:
                if ((gCourseEndFlags & 0x80000) != 0) {
                    gCourseEndFlags |= 0x20000;
                    if (IsNodeKindWorldFlagSet() == 0 || mParamIndex == 0 || mParamIndex == 2) {
                        mBreakPos.x = mPathTargetPos.x;
                        mBreakPos.y = mPathTargetPos.y;
                        mBreakPos.z = mPathTargetPos.z;
                        mBreakPos.x = mBreakPos.x + 0x10000;
                        mBreakPos.y = mBreakPos.y + 0x40000;
                        if ((mCreationParam & 1) != 0) {
                            mScrollTargetX = (gViewLeft[0] + (gViewWidth[0] + 0xa0000)) & 0x0ffff000;
                        } else {
                            mScrollTargetX = (gViewLeft[0] + gViewWidth[0]) & 0x0ffff000;
                        }
                        if (mParamIndex != 5) {
                            switch (mParamIndex) {
                                case 0:
                                case 3:
                                case 4:
                                    break;
                                case 1:
                                case 2:
                                    mBreakPos.y = mBreakPos.y + 0x10000;
                                    break;
                            }
                            Vector z(0, 0, 0);
                            mBreakCount = z.x;
                            mStepTimer = KOOPA_KEY_START_DELAY_FRAMES;
                            mCarriedState = KOOPA_KEY_CARRIED_CLEAR_TILE_COLUMN;
                        } else {
                            mStepTimer = KOOPA_KEY_START_DELAY_FRAMES;
                            mCarriedState = KOOPA_KEY_CARRIED_SET_FLAG_BEFORE_ZOOM;
                        }
                    } else {
                        mCarriedState = KOOPA_KEY_CARRIED_UNTIL_END_FLAG_CLEARED;
                    }
                }
                break;
            case 1:
                break;
            case KOOPA_KEY_CARRIED_CLEAR_TILE_COLUMN:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    if (mBreakCount == 0) {
                        gCourseEndFlags |= 0x4000000;
                        gCourseSceneFlags |= COURSE_SCENE_FLAG_COUNTER_OFFSET;
                    }
                    mStepTimer = 8;
                    BOOL reachedCountLimit = FALSE;
                    switch (mParamIndex) {
                        case 0:
                            reachedCountLimit = AdvanceBreakTilesDownUntilCount(4);
                            break;
                        case 1:
                            reachedCountLimit = AdvanceBreakTilesDownUntilCount(5);
                            break;
                        case 2:
                            reachedCountLimit = AdvanceBreakTilesDownUntilCount(5);
                            break;
                        case 3:
                            reachedCountLimit = AdvanceBreakTilesDownUntilCount(4);
                            break;
                        case 4:
                            reachedCountLimit = AdvanceBreakTilesDownUntilCount(4);
                            break;
                        case 5:
                        case 6:
                        case 7:
                        case 8:
                            break;
                    }
                    if (reachedCountLimit != 0) {
                        mStepTimer = KOOPA_KEY_ZOOM_DELAY_FRAMES;
                        mCarriedState = KOOPA_KEY_CARRIED_ZOOM;
                    }
                }
                break;
            case KOOPA_KEY_CARRIED_ZOOM:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    StartZoomChange(0x1000, 20, 0, 0);
                    gScrollTargetX = mScrollTargetX;
                    gHorizontalToTargetActive = 1;
                    if (mParamIndex != 5) {
                        mStepTimer = FRAMES_PER_SECOND / 2;
                    } else {
                        mStepTimer = 10;
                    }
                    mCarriedState = KOOPA_KEY_CARRIED_SET_END_FLAG;
                }
                break;
            case KOOPA_KEY_CARRIED_SET_FLAG_BEFORE_ZOOM:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    gCourseEndFlags |= 0x4000000;
                    mStepTimer = 8;
                    mCarriedState = KOOPA_KEY_CARRIED_ZOOM;
                }
                break;
            case KOOPA_KEY_CARRIED_SET_END_FLAG:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    gCourseEndFlags |= 0x40000;
                    mCarriedState = KOOPA_KEY_CARRIED_UNTIL_VIEW_NEAR_TARGET;
                }
                break;
            case KOOPA_KEY_CARRIED_UNTIL_VIEW_NEAR_TARGET:
                if (gViewLeft[0] >= mScrollTargetX - 0x50000) {
                    gCourseEndFlags &= ~0x40000;
                    if (IsNodeKindWorldFlagSet() == 0) {
                        mCarriedState = KOOPA_KEY_CARRIED_UNTIL_VIEW_CLOSER;
                    } else {
                        mStepTimer = FRAMES_PER_SECOND / 2;
                        mCarriedState = KOOPA_KEY_CARRIED_ADVANCE_PEACH;
                    }
                }
                break;
            case KOOPA_KEY_CARRIED_UNTIL_VIEW_CLOSER:
                if (gViewLeft[0] >= mScrollTargetX - 0x38000) {
                    gCourseEndFlags |= 0x200000;
                    mCarriedState = KOOPA_KEY_CARRIED_STORE_SCROLL_LIMITS;
                }
                break;
            case KOOPA_KEY_CARRIED_STORE_SCROLL_LIMITS:
                if (mScrollTargetX == gViewLeft[0]) {
                    gTileMapView->StoreScrollLimit((mScrollTargetX << 4) >> 16, 1);
                    gTileMapView->StoreScrollLimit((s16) ((mScrollTargetX >> 12) + 0x100), 0);
                    gViewScrollMode = 1;
                    StartZoomChange(0xc00, 20, 0, 0);
                    mCarriedState = KOOPA_KEY_CARRIED_UNTIL_END_FLAG_SET;
                    mStepTimer = 5 * FRAMES_PER_SECOND;
                }
                break;
            case KOOPA_KEY_CARRIED_UNTIL_END_FLAG_SET:
                if ((gCourseEndFlags & 0x100000) != 0) {
                    gCourseEndFlags |= 0x10;
                    mCarriedState = KOOPA_KEY_CARRIED_DONE;
                }
                break;
            case 8:
            case 9:
                break;
            case KOOPA_KEY_CARRIED_ADVANCE_PEACH:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    Vector soundPos(GetObjectBySlot(0)->mPos);
                    StartSoundId(SE_VOC_JRDM_UN_02, &soundPos);
                    ((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mAdvanceRequested = 1;
                    mStepTimer = FRAMES_PER_SECOND;
                    mCarriedState = KOOPA_KEY_CARRIED_SET_FLAG_COUNT_DOWN;
                }
                break;
            case KOOPA_KEY_CARRIED_SET_FLAG_COUNT_DOWN:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    gCourseEndFlags |= 0x40000;
                    mStepTimer = 2 * FRAMES_PER_SECOND;
                    mCarriedState = KOOPA_KEY_CARRIED_SET_END_FLAG_THEN_DONE;
                }
                break;
            case KOOPA_KEY_CARRIED_SET_END_FLAG_THEN_DONE:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    gCourseEndFlags |= 0x10;
                    mCarriedState = KOOPA_KEY_CARRIED_DONE;
                }
                break;
            case KOOPA_KEY_CARRIED_UNTIL_END_FLAG_CLEARED:
                if ((gCourseEndFlags & 0x20000) == 0) {
                    mStepTimer = KOOPA_KEY_PLACEMENT_DELAY_FRAMES;
                    mCarriedState = KOOPA_KEY_CARRIED_SET_PLACEMENT;
                }
                break;
            case KOOPA_KEY_CARRIED_SET_PLACEMENT:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    u32 courseEndFlags = gCourseEndFlags;
                    gScreenTransitionHolder.mScreenTransition.mPlacementKind =
                        TRANSITION_PLACEMENT_SLOT_TILE_BY_POWER;
                    gCourseEndFlags = courseEndFlags | 0x10;
                    mCarriedState = KOOPA_KEY_CARRIED_DONE;
                }
                break;
        }
    }
    return TRUE;
}

BOOL KoopaKey::AdvanceFirstStepOnly() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    }
    return TRUE;
}

void KoopaKey::StartBeingThrown() {
    mRotation.mAngleY = 0;
}

void KoopaKey::StopBeingThrown() {
    mCollider.mParams.mContactCallback = RecordPlayerContact;
    SetCurrentFunc(&gKoopaKeyDefaultFuncEntry);
}

BOOL KoopaKey::TryCreateModelsOrLocateTexture() {
    return mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_KOOPA_KEY_NSBMD), 0, 0) != 0;
}

s32 KoopaKey::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x20;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x20;
    mViewBoundsSize.mX = 0x40;
    mViewBoundsSize.mY = 0x40;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mPos.z = 0x180000;
    mScale.x = 0x4800;
    mScale.y = 0x4800;
    mScale.z = 0x4800;
    mCollider.SetupCollider(this, &gKoopaKeyColliderParams, 0);
    mCollider.RemoveFromColliderList();
    mMainTileContact.SetBoundsFromObject(this, &gKoopaKeyTopBounds, NULL, &gKoopaKeySideBounds, NULL);
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mAlpha = 0xff;
    if (mCreationParam & 1) {
        s32 viewLeftLimit = gViewLeft[0] << 4 >> 16;
        gTileMapView->StoreScrollLimit(viewLeftLimit, 1);
        gTileMapView->StoreScrollLimit((s16) (viewLeftLimit + 0x100), 0);
        PositionMarker *marker = (PositionMarker *) FindNextObjectOfKind(PROCESS_KIND_POSITION_MARKER, NULL);
        Vector *markerPos = &marker->mPos;
        Vector markerPosCopy = *markerPos;
        markerPosCopy.x = (gViewLeft[0] & 0x0ffff000) + 0xf0000;
        marker->mPos = markerPosCopy;
        markerPosCopy.y = markerPosCopy.y - 0x10000;
        markerPosCopy.x = (gViewLeft[0] & 0x0ffff000) + 0x230000;
        CreateWithStartValues(0x72, 0x15, &markerPosCopy, NULL, NULL, NULL);
        u16 roundedViewLeft = ((vu32) (gViewLeft[0] << 4) >> 16) + 15 & 0xfff0;
        u16 roundedViewTop = ((u32) (gViewTop[0] << 4) >> 16) + 15 & 0xfff0;
        gTileMapView->CopyTileRegion(roundedViewLeft + 0x180, roundedViewTop, 0, roundedViewTop + 0x100);
    }
    mParamObjectId = FindNextObjectOfKind(0x72, NULL)->mId;
    mParamObjectParam = FindObjectById(mParamObjectId)->mCreationParam;
    mParamIndex = mParamObjectParam & 0xf;
    mUnk_514 = mParamObjectParam >> 20 & 0xff;
    if (mParamIndex == 3) {
        Vector effectPos;
        ReactiveObject *blockObject = (ReactiveObject *) FindNextObjectOfKind(PROCESS_KIND_BLOCK, NULL);
        Vector *blockPos = &blockObject->mPos;
        effectPos.x = blockPos->x;
        effectPos.y = blockPos->y;
        effectPos.z = blockPos->z;
        effectPos.y = effectPos.y + 0x10000;
        CreateEmitters121And122At(effectPos);
        blockObject->RequestEnd();
        PlainRideHeightMushroom *mushroom =
            (PlainRideHeightMushroom *) FindNextObjectOfKind(PROCESS_KIND_PLAIN_RIDE_HEIGHT_MUSHROOM, NULL);
        while (1) {
            if (mushroom == NULL) {
                break;
            }
            BOOL isRemoved = mushroom->mCurrentFunc == &PlainRideHeightMushroom::AdvanceRemoved;
            if (isRemoved == 0) {
                Vector *mushroomPos = &mushroom->mPos;
                effectPos.x = mushroomPos->x;
                effectPos.y = mushroomPos->y;
                effectPos.z = mushroomPos->z;
                effectPos.y = effectPos.y + 0x30000;
                CreateEmitters118To120At(effectPos);
                mushroom->RequestEnd();
            }
            mushroom =
                (PlainRideHeightMushroom *) FindNextObjectOfKind(PROCESS_KIND_PLAIN_RIDE_HEIGHT_MUSHROOM, mushroom);
        }
    }
    SetCurrentFunc(&gKoopaKeyDefaultFuncEntry);
    mPendingReactions = 1;
    mIsExecuteHoldSkipped = 1;
    mVisible = 1;
    return 1;
}

BOOL KoopaKey::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    return TRUE;
}

void KoopaKey::UpdateCarriedPlacement() {
    s32 depthOffset = 0x4000;
    s32 verticalOffset = -0x2000;
    if (mCurrentFuncEntry != &gKoopaKeyCarriedFuncEntry) {
        return;
    }
    if (gSharedSlotIndex == -1) {
        return;
    }
    mOwnerSlot = gSharedSlotIndex;
    SlotPlayer *slotPlayer = GetObjectBySlot(gSharedSlotIndex);
    s32 power = slotPlayer->mPower;
    BOOL isPowerZero = power == 0;
    if (isPowerZero != 0) {
        depthOffset += 0x1000;
        if (slotPlayer->IsDownKeyDownWrapper()) {
            verticalOffset += 0x2000;
        }
    } else {
        BOOL isPowerOne = power == 1;
        if (isPowerOne != 0) {
            if (slotPlayer->IsDownKeyDownWrapper()) {
                verticalOffset += 0x1000;
            }
        }
    }
    PlaceAtCarrier(depthOffset, verticalOffset, 0);
}

s32 KoopaKey::DrawObject() {
    if (mVisible != 0) {
        UpdateCarriedPlacement();
        Vector drawPos(mPos);
        Rotation drawRotation(mRotation);
        drawPos.y = drawPos.y + 0xc000;
        RefreshDrawScale();
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
        ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
        mModel.mDrawMatrix = gScratchMatrix;
        mModel.DrawWithScale(&mDrawScale);
    }
    return 1;
}
