#include "coop.h"  // PORT: coop
#include "ov040/koopa_jr_demo.h"
#include "main/save_blocks.h"
#include "autoload_2/process_create_delete.h"
#include "ov040/peach_and_sign.h"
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
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/rect_records.h"
#include "ov000/course_scene.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"

// Values of mSequenceStep in AdvanceFlagSequence.
#define KOOPA_JR_DEMO_FLAG_STEP_COURSE_END_FLAG 0
#define KOOPA_JR_DEMO_FLAG_STEP_CHARGE_FLAG 1
#define KOOPA_JR_DEMO_FLAG_STEP_GAU_RESTARTS 2
#define KOOPA_JR_DEMO_FLAG_STEP_ROTATE_TO_FACING 4
#define KOOPA_JR_DEMO_FLAG_STEP_WALK_FLAG 5
#define KOOPA_JR_DEMO_FLAG_STEP_WALK_END_FLAG 6
#define KOOPA_JR_DEMO_FLAG_STEP_WALK_ON 7
#define KOOPA_JR_DEMO_FLAG_STEP_CHARGE_ANIMATION 20
#define KOOPA_JR_DEMO_FLAG_STEP_ZOOM_REACHED 21
#define KOOPA_JR_DEMO_FLAG_STEP_START_GAU 22
#define KOOPA_JR_DEMO_FLAG_STEP_SET_END_FLAG 40
#define KOOPA_JR_DEMO_FLAG_STEP_DONE 41

// Values of mSequenceStep in AdvanceReplaceTiles.
#define KOOPA_JR_DEMO_REPLACE_STEP_START 0
#define KOOPA_JR_DEMO_REPLACE_STEP_REPLACE_TILES 1
#define KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES 2
#define KOOPA_JR_DEMO_REPLACE_STEP_FINISH 3

// Values of mSequenceStep in AdvanceJumpSequence.
#define KOOPA_JR_DEMO_JUMP_BEFORE_LAUNCH 0
#define KOOPA_JR_DEMO_JUMP_AFTER_LAUNCH 1

// Values of mJumpStep in AdvanceJumpSequence and AdvanceJumpForward.
#define KOOPA_JR_DEMO_JUMP_STEP_ANIMATION_END 0
#define KOOPA_JR_DEMO_JUMP_STEP_RISE 1
#define KOOPA_JR_DEMO_JUMP_STEP_AIRBORNE 2
#define KOOPA_JR_DEMO_JUMP_STEP_JUMP_FORWARD 3

// Value of mKind whose AdvanceUntilPlayerNear moves the Chorotank.
#define KOOPA_JR_DEMO_KIND_CHOROTANK 5

enum {
    HANDLER_ADVANCE_ANIMATION_ONCE,
    HANDLER_ADVANCE_ROTATE_TO_FACING,
    HANDLER_ADVANCE_JUMP_SEQUENCE,
    HANDLER_ADVANCE_JUMP_FORWARD,
    HANDLER_ADVANCE_REPLACE_TILES,
    HANDLER_ADVANCE_FLAG_SEQUENCE,
    HANDLER_ADVANCE_FALL,
    HANDLER_ADVANCE_UNTIL_PLAYER_NEAR,
};

Process *CreateKind114(void) {
    return new KoopaJrDemo();
}

BOOL LoadKoopaJrDemoAndPeachFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_DEMO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_DEMO_NSBVA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_DEMO_NSBCA, 0);
    LoadPeachFilesAndW3SignAndW6Sign();
    return TRUE;
}

BOOL KoopaJrDemo::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_KOOPAJR_DEMO_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_KOOPAJR_DEMO_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *visibilityFile = FindSlotFileData(FILE_ENEMY_KOOPAJR_DEMO_NSBVA);
    return ((AnimationHolder *) &mVisibilityAnimation)
               ->InitAnimationObject(&mModel.mRenderObject, visibilityFile, 0, NULL) != 0;
}

BOOL KoopaJrDemo::SetCurrentFunc(KoopaJrDemoFn *newFuncEntry) {
    if (mCurrentFuncEntry != NULL) {
        mCurrentFuncStep = -1;
        (this->*(*mCurrentFuncEntry))();
    }
    mCurrentFuncEntry = newFuncEntry;
    mCurrentFuncStep = 0;
    (this->*(*mCurrentFuncEntry))();
    return TRUE;
}

void KoopaJrDemo::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gDemoUntilPlayerNearFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void KoopaJrDemo::ReactToProjectile() {}

BOOL KoopaJrDemo::AdvanceUntilPlayerNear() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(2, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (step != -1) {
        if (mHasCreatedObject == 0) {
            mHasCreatedObject = 1;
            if (mKind != KOOPA_JR_DEMO_KIND_CHOROTANK && mKind != 8) {
                Vector createPos;
                if ((u32) (mKind - 6) <= 1) {
                    ReactiveObject *tileClearSwitch =
                        (ReactiveObject *) FindNextObjectOfKind(PROCESS_KIND_TILE_CLEAR_SWITCH, NULL);
                    Vector *tileClearSwitchPos = &tileClearSwitch->mPos;
                    mTileMarkPos.x = tileClearSwitchPos->x;
                    mTileMarkPos.y = tileClearSwitchPos->y;
                    mTileMarkPos.z = tileClearSwitchPos->z;
                    mTileMarkPos.y = mTileMarkPos.y + 0x10000;
                    createPos.x = mTileMarkPos.x;
                    createPos.y = mTileMarkPos.y;
                    createPos.z = mTileMarkPos.z;
                    createPos.x = createPos.x + 0xd0000;
                    createPos.y = createPos.y - 0x30000;
                } else {
                    PositionMarker *positionMarker =
                        (PositionMarker *) FindNextObjectOfKind(PROCESS_KIND_POSITION_MARKER, NULL);
                    Vector *positionMarkerPos = &positionMarker->mPos;
                    mTileMarkPos.x = positionMarkerPos->x;
                    mTileMarkPos.y = positionMarkerPos->y;
                    mTileMarkPos.z = positionMarkerPos->z;
                    createPos.x = mTileMarkPos.x;
                    createPos.y = mTileMarkPos.y;
                    createPos.z = mTileMarkPos.z;
                    switch (mKind) {
                        case 0:
                            createPos.x = createPos.x + 0xc0000;
                            createPos.y = createPos.y - 0x10000;
                            break;
                        case 1:
                            createPos.x = createPos.x + 0xd0000;
                            createPos.y = createPos.y - 0x10000;
                            break;
                        case 2:
                            createPos.x = createPos.x + 0xc0000;
                            createPos.y = createPos.y - 0x10000;
                            break;
                        case 3:
                            createPos.x = createPos.x + 0xd0000;
                            createPos.y = createPos.y - 0x20000;
                            break;
                        case 4:
                            createPos.x = createPos.x + 0xc0000;
                            createPos.y = createPos.y - 0x30000;
                            break;
                    }
                }
                Process *createdProcess =
                    CreateWithStartValues(PROCESS_KIND_PEACH_AND_SIGN, 1, &createPos, NULL, NULL, NULL);
                if (createdProcess != NULL) {
                    mCreatedObjectId = createdProcess->mId;
                    mCreatedObject = FindObjectById(mCreatedObjectId);
                }
            }
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        s32 horizontalDistance;
        s32 verticalDistance;
        SlotPlayer *nearestPlayer = FindNearestSlotObject(&horizontalDistance, &verticalDistance);
        s32 distance = horizontalDistance;
        if (distance < 0) {
            distance = -distance;
        }
        // PORT: coop. One who runs ahead can come here before the tank is awake: the scene waits for it
        if (coop_campaign() && mKind == KOOPA_JR_DEMO_KIND_CHOROTANK && FindNextObjectOfKind(PROCESS_KIND_CHOROTANK, NULL) == NULL) distance = 0x7fffffff;
        if (distance < gTriggerDistances[mKind]) {
            nearestPlayer->mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
            nearestPlayer->mMoveSpeed = 0;
            if ((nearestPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                nearestPlayer->StartGoalJumpSurpriseOrFacingZero(1);
                gCourseGateFlags |= 1;
                StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
                gTimeRemainingGateFlags |= 0x10;
                if (mKind == KOOPA_JR_DEMO_KIND_CHOROTANK) {
                    ReactiveObject *chorotank = (ReactiveObject *) FindNextObjectOfKind(PROCESS_KIND_CHOROTANK, NULL);
                    Vector *chorotankPos = &chorotank->mPos;
                    s32 x = chorotankPos->x;
                    s32 y = chorotankPos->y;
                    s32 z = chorotankPos->z;
                    chorotank->mPos.x = x - 0x160000;
                    chorotank->mPos.y = y;
                    chorotank->mPos.z = z;
                } else {
                    s32 zoneRectBuffer[8];
                    FindZoneRectById(mZoneId & 0xff, &zoneRectBuffer[4]);
                    gTileMapView->StoreScrollLimit((zoneRectBuffer[4] << 4) >> 16, 1);
                    mScrollLimitX = zoneRectBuffer[4];
                }
                SetCurrentFunc(&gDemoFallFuncEntry);
                gIsEntryObjectsSkipped = 1;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceFall() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        if (mIsInvisible == 0) {
            mModel.mFrameIndexCounter.AdvanceFrame();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                if (mKind == 1) {
                    ReplaceTileColumn();
                }
                SetCurrentFunc(&gAnimationOnceFuncEntry);
            }
        } else {
            if (mKind == 1) {
                ReplaceTileColumn();
                WriteFlagAndFlagTimer((mFirstFlagHandle - 1), 0, 1, 0, 0);
            }
            SetCurrentFunc(&gReplaceTilesFuncEntry);
        }
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceAnimationOnce() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
        mSoundTimer = 20;
    } else if (mCurrentFuncStep != -1) {
        mModel.mFrameIndexCounter.AdvanceFrame();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gRotateToFacingFuncEntry);
        }
        mSoundTimer = mSoundTimer - 1;
        if (mSoundTimer == 0) {
            StartSoundId(SE_EMY_KPJR_LAUGH, &mPos);
        }
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceRotateToFacing() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mFacing = mFacing ^ 1;
        mModel.StartAnimation(2, 0, 0x800, 0);
    } else if (mCurrentFuncStep != -1) {
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            if (mKind == 2) {
                SetCurrentFunc(&gJumpSequenceFuncEntry);
            } else {
                SetCurrentFunc(&gJumpForwardFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceJumpSequence() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mSequenceStep = KOOPA_JR_DEMO_JUMP_BEFORE_LAUNCH;
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_ANIMATION_END;
        mVelocity.x = 0;
        mVelocity.y = 0;
    } else if (mCurrentFuncStep != -1) {
        switch (mJumpStep) {
            case KOOPA_JR_DEMO_JUMP_STEP_ANIMATION_END:
                if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    mVelocity.x = 0x1c00;
                    mVelocity.y = 0x6000;
                    mSequenceStep = mSequenceStep + 1;
                    StartSoundId(SE_EMY_KPJR_JUMP, &mPos);
                    mModel.StartAnimation(4, 0x40000000, 0x800, 0);
                    mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_RISE;
                }
                break;
            case KOOPA_JR_DEMO_JUMP_STEP_RISE:
                AdvanceVelocityY();
                AdvancePositionByAngle();
                if (mVelocity.y < 0) {
                    mModel.StartAnimation(5, 0x40000000, 0x800, 0);
                    mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_AIRBORNE;
                }
                break;
            case KOOPA_JR_DEMO_JUMP_STEP_AIRBORNE:
                AdvanceVelocityY();
                AdvancePositionByAngle();
                if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                    mVelocity.x = 0;
                    mVelocity.y = 0;
                    StartSoundId(SE_EMY_KPJR_LAND, &mPos);
                }
                switch (mSequenceStep) {
                    case KOOPA_JR_DEMO_JUMP_BEFORE_LAUNCH:
                        break;
                    case KOOPA_JR_DEMO_JUMP_AFTER_LAUNCH:
                        if (mVelocity.y < 0) {
                            if (mStartPosY + 0x40000 > mPos.y) {
                                WriteFlagAndFlagTimer((mFirstFlagHandle - 1), 0, 1, 0, 0);
                                mVelocity.x = 0;
                                mVelocity.y = 0;
                                mModel.StartAnimation(6, 0x40000000, 0x800, 0);
                                mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_JUMP_FORWARD;
                                mVelocity.x = 0;
                                mVelocity.y = 0;
                            }
                        }
                        break;
                }
                break;
            case KOOPA_JR_DEMO_JUMP_STEP_JUMP_FORWARD:
                if ((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16 == 6) {
                    SetCurrentFunc(&gJumpForwardFuncEntry);
                }
                break;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceJumpForward() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mSequenceStep = KOOPA_JR_DEMO_JUMP_BEFORE_LAUNCH;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_ANIMATION_END;
        if (mKind == 2) {
            mModel.StartAnimation(4, 0x40000000, 0x800, 0);
            mVelocity.x = 0x3000;
            mVelocity.y = 0x6000;
            mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_AIRBORNE;
        } else {
            mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        }
    } else if (mCurrentFuncStep != -1) {
        switch (mJumpStep) {
            case KOOPA_JR_DEMO_JUMP_STEP_ANIMATION_END:
                if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    StartSoundId(SE_EMY_KPJR_JUMP, &mPos);
                    mModel.StartAnimation(4, 0x40000000, 0x800, 0);
                    mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_RISE;
                    mVelocity.x = 0x3000;
                    mVelocity.y = 0x4c00;
                }
                break;
            case KOOPA_JR_DEMO_JUMP_STEP_RISE:
                AdvanceVelocityY();
                AdvancePositionByAngle();
                if (mVelocity.y < 0) {
                    mModel.StartAnimation(5, 0x40000000, 0x800, 0);
                    mJumpStep = KOOPA_JR_DEMO_JUMP_STEP_AIRBORNE;
                }
                break;
            case KOOPA_JR_DEMO_JUMP_STEP_AIRBORNE:
                ApproachTargetVelocityX();
                AdvanceVelocityY();
                AdvancePositionByAngle();
                break;
        }
        BoundsRect boundsRect;
        boundsRect.mOffsetX = 0;
        boundsRect.mOffsetY = mBoundsOffset.mY << 12;
        boundsRect.mHalfWidth = 0x10000;
        boundsRect.mHalfHeight = mViewBoundsSize.mY << 11;
        if (IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot) != 0) {
            SetCurrentFunc(&gReplaceTilesFuncEntry);
            if (mKind == 1) {
                WriteFlagAndFlagTimer((mFirstFlagHandle - 1), 0, 1, 0, 0);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void KoopaJrDemo::StoreZoneScrollLimits() {
    s32 zoneRect[4];
    FindZoneRectById(mZoneId & 0xff, zoneRect);
    s32 zoneRight = zoneRect[0] + zoneRect[2];
    gTileMapView->StoreScrollLimit((zoneRect[0] << 4) >> 16, 1);
    gTileMapView->StoreScrollLimit((zoneRight << 4) >> 16, 0);
}

void KoopaJrDemo::ReplaceTileAtMarker(u32 replaceLimit, BOOL createsEffects) {
    gTileMapView->WriteTileValueFromTable(mTileMarkPos.x >> 12, -mTileMarkPos.y >> 12, 0x88, 0);
    if (createsEffects != 0) {
        Vector particlePos(mTileMarkPos);
        particlePos.x += 0x8000;
        particlePos.y -= 0x8000;
        CreateEmitters121And122At(particlePos);
        StartSoundId(SE_OBJ_BLOCK_BREAK, &particlePos);
    }
    mTileMarkPos.y += 0x10000;
    mReplacedCount = mReplacedCount + 1;
    mStateCounter = 8;
    if (mReplacedCount >= replaceLimit) {
        mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES;
        mStateCounter = 60;
    }
}

void KoopaJrDemo::ReplaceTileAtPosition(u32 replaceLimit, Vector *position, BOOL createsEffects) {
    gTileMapView->WriteTileValueFromTable((position->x + 0x10000) >> 12, -position->y >> 12, 0x88, 0);
    Vector particlePos;
    particlePos.x = position->x;
    particlePos.y = position->y;
    particlePos.z = position->z;
    if (createsEffects != 0) {
        particlePos.x += 0x18000;
        particlePos.y -= 0x8000;
        CreateEmitters121And122At(particlePos);
        StartSoundId(SE_OBJ_BLOCK_BREAK, &particlePos);
    }
    if (mKind == 0 || mKind == 4) {
        if (mReplacedCount >= replaceLimit) {
            gTileMapView->WriteTileValueFromTable((position->x + 0x10000) >> 12, -mTileMarkPos.y >> 12, 0x88, 0);
            if (createsEffects != 0) {
                particlePos.y += 0x18000;
                CreateEmitters121And122At(particlePos);
            }
            if (mKind == 4) {
                gTileMapView->WriteTileValueFromTable((position->x + 0x10000) >> 12, -(mTileMarkPos.y + 0x10000) >> 12,
                                                      0x88, 0);
            }
        }
    }
}

void KoopaJrDemo::ReplaceTileAtMarkerWithSound(u32 replaceLimit) {
    gTileMapView->WriteTileValueFromTable(mTileMarkPos.x >> 12, -mTileMarkPos.y >> 12, 0x88, 0);
    Vector particlePos(mTileMarkPos);
    particlePos.x += 0x8000;
    particlePos.y -= 0x8000;
    CreateEmitters121And122At(particlePos);
    StartSoundId(SE_OBJ_BLOCK_BREAK, &particlePos);
    mTileMarkPos.y += 0x10000;
    mReplacedCount = mReplacedCount + 1;
    mStateCounter = 8;
    if (mReplacedCount >= replaceLimit) {
        mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES;
        mStateCounter = 60;
    }
}

void KoopaJrDemo::ReplaceTileColumn() {
    Vector tilePos(mTileMarkPos);
    tilePos.y += 0xe0000;
    tilePos.x -= 0x190000;
    for (s32 i = 0; i < 9; i++) {
        gTileMapView->WriteTileValueFromTable(tilePos.x >> 12, -tilePos.y >> 12, 0x88, 0);
        tilePos.y -= 0x10000;
    }
}

BOOL KoopaJrDemo::AdvanceReplaceTiles() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mStateCounter = 1;
        mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_REPLACE_TILES;
        if (mKind == KOOPA_JR_DEMO_KIND_CHOROTANK) {
            mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES;
            mStateCounter = 60;
        }
        mTileMarkPos.x += 0x10000;
        mReplacedCount = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != -1) {
        u32 sequenceStep = mSequenceStep;
        if (sequenceStep == KOOPA_JR_DEMO_REPLACE_STEP_START) {
            mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_REPLACE_TILES;
            mStateCounter = 1;
        } else if (sequenceStep == KOOPA_JR_DEMO_REPLACE_STEP_REPLACE_TILES) {
            mStateCounter = mStateCounter - 1;
            if (mStateCounter == 0) {
                u32 kind = mKind;
                if (kind == 0) {
                    ReplaceTileAtMarker(4, TRUE);
                    Vector replacePos(mTileMarkPos);
                    replacePos.x -= 0x100000;
                    replacePos.y -= 0x10000;
                    ReplaceTileAtPosition(4, &Vector(replacePos), TRUE);
                } else if (kind == 1) {
                    ReplaceTileAtMarker(5, TRUE);
                } else if (kind == 2) {
                    BOOL isReady = TRUE;
                    if (mIsInvisible != 0) {
                        if ((mScrollLimitX & 0xfff000) != gViewLeft[0]) {
                            isReady = FALSE;
                        }
                    }
                    if (isReady != 0) {
                        ReplaceTileAtMarker(5, FALSE);
                        Vector replacePos(mTileMarkPos);
                        replacePos.x -= 0x120000;
                        replacePos.y -= 0x10000;
                        ReplaceTileAtPosition(4, &Vector(replacePos), TRUE);
                        if (mSequenceStep == KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES) {
                            if (mIsInvisible != 0) {
                                mStateCounter = 10;
                            }
                        }
                    } else {
                        mStateCounter = 1;
                    }
                } else if (kind == 3) {
                    while (1) {
                        ReplaceTileAtMarker(4, FALSE);
                        Vector replacePos(mTileMarkPos);
                        replacePos.x -= 0x180000;
                        replacePos.y -= 0x10000;
                        ReplaceTileAtPosition(4, &Vector(replacePos), FALSE);
                        if (mSequenceStep == KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES) {
                            break;
                        }
                    }
                } else if (kind == 4) {
                    ReplaceTileAtMarker(4, TRUE);
                    Vector replacePos(mTileMarkPos);
                    replacePos.x -= 0x120000;
                    replacePos.y -= 0x10000;
                    ReplaceTileAtPosition(4, &Vector(replacePos), FALSE);
                } else if (kind == KOOPA_JR_DEMO_KIND_CHOROTANK) {
                    mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES;
                    mStateCounter = 60;
                } else if (kind == 6) {
                    ReplaceTileAtMarkerWithSound(4);
                } else if (kind == 7) {
                    ReplaceTileAtMarkerWithSound(4);
                } else {
                    mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES;
                    mStateCounter = 60;
                }
            }
        } else if (sequenceStep == KOOPA_JR_DEMO_REPLACE_STEP_AFTER_TILES) {
            s32 kindCopy = mKind;
            if (kindCopy == KOOPA_JR_DEMO_KIND_CHOROTANK) {
                if (kindCopy != KOOPA_JR_DEMO_KIND_CHOROTANK) {
                    StoreZoneScrollLimits();
                }
                WriteFlagAndFlagTimer((mFirstFlagHandle - 1), 0, 1, 0, 0);
                if (mIsInvisible == 0) {
                    StartSeqRememberingId(BGM_BOSS);
                }
                RequestEnd();
            } else {
                if (mStateCounter != 0) {
                    mStateCounter = mStateCounter - 1;
                }
                if (mStateCounter == 0) {
                    mSequenceStep = KOOPA_JR_DEMO_REPLACE_STEP_FINISH;
                }
            }
        } else if (sequenceStep == KOOPA_JR_DEMO_REPLACE_STEP_FINISH) {
            StoreZoneScrollLimits();
            if (mKind != 1) {
                WriteFlagAndFlagTimer((mFirstFlagHandle - 1), 0, 1, 0, 0);
            }
            if (mKind == 4) {
                StartSeqRememberingId(BGM_BOSS);
            }
            if (mKind != KOOPA_JR_DEMO_KIND_CHOROTANK && mKind != 8) {
                PeachAndSign *peachAndSign = (PeachAndSign *) mCreatedObject;
                Vector *peachAndSignPos = &peachAndSign->mPos;
                Vector newPos;
                newPos.x = peachAndSignPos->x;
                newPos.y = peachAndSignPos->y;
                newPos.z = peachAndSignPos->z;
                newPos.x -= 0x20000;
                mPos.x = newPos.x;
                mPos.y = newPos.y;
                mPos.z = newPos.z;
                mRotation.mAngleY = 0;
                SetCurrentFunc(&gFlagSequenceFuncEntry);
            } else {
                RequestEnd();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceFlagSequence() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mPos.z = 0x40000;
        mUnk_53c = 0;
        mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_COURSE_END_FLAG;
        if (IsNodeKindWorldFlagSet() != 0) {
            mStateCounter = 0x50;
            mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_SET_END_FLAG;
        }
    } else if (mCurrentFuncStep != -1) {
        switch (mSequenceStep) {
            case KOOPA_JR_DEMO_FLAG_STEP_COURSE_END_FLAG:
                if (gCourseEndFlags & 0x40000) {
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_CHARGE_FLAG;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_CHARGE_FLAG:
                if (gCourseEndFlags & 0x200000) {
                    mVelocity.x = 0;
                    mVelocity.y = 0;
                    mVelocity.z = 0;
                    mModel.StartAnimation(7, 0x40000000, 0x1000, 0);
                    StartSoundId(SE_EMY_KPJR_CHARGE_V, &mPos);
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_CHARGE_ANIMATION;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_CHARGE_ANIMATION:
                if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_ZOOM_REACHED;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_ZOOM_REACHED:
                if (gZoom[0] == 0xc00) {
                    mStateCounter = 10;
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_START_GAU;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_START_GAU:
                mStateCounter = mStateCounter - 1;
                if (mStateCounter == 0) {
                    mModel.StartAnimation(8, 0, 0x1000, 0);
                    StartSoundId(SE_EMY_KPJR_GAU, &mPos);
                    mStateCounter = 0;
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_GAU_RESTARTS;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_GAU_RESTARTS:
                if ((u16) (mModel.mFrameIndexCounter.mFramePosition >> 12) == 0) {
                    mStateCounter = mStateCounter + 1;
                    if (mStateCounter >= 2) {
                        mModel.StartAnimation(10, 0, 0x1000, 0);
                        gCourseEndFlags &= ~0x200000;
                        mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_ROTATE_TO_FACING;
                    } else {
                        StartSoundId(SE_EMY_KPJR_GAU, &mPos);
                    }
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_ROTATE_TO_FACING:
                mRotation.mAngleY = mRotation.mAngleY + gRotateYawPerCallByFacing[0];
                if (mRotation.mAngleY == gFacingAngleY[0]) {
                    mVelocity.x = 0x2000;
                    mStateCounter = 18;
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_WALK_FLAG;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_WALK_FLAG:
                mStateCounter = mStateCounter - 1;
                if (mStateCounter == 0) {
                    gCourseEndFlags |= 0x800000;
                    mStateCounter = 60;
                    if (gSaveCache.mWorldIndex == 1 || gSaveCache.mWorldIndex == 4) {
                        if (((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPower == SLOT_PLAYER_STATE_POWER_TINY) {  // PORT: coop, was GetObjectBySlot(0)
                            mStateCounter = 90;
                        }
                    }
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_WALK_END_FLAG;
                }
                ApproachTargetVelocityX();
                AdvancePositionByAngle();
                if ((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16 == 3 ||
                    (u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16 == 13) {
                    StartSoundId(SE_EMY_KPJR_FOOTNOTE, &mPos);
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_WALK_END_FLAG:
                if ((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16 == 3 ||
                    (u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16 == 13) {
                    StartSoundId(SE_EMY_KPJR_FOOTNOTE, &mPos);
                }
                mStateCounter = mStateCounter - 1;
                if (mStateCounter == 0) {
                    gCourseEndFlags |= 0x100000;
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_WALK_ON;
                }
                ApproachTargetVelocityX();
                AdvancePositionByAngle();
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_WALK_ON:
                ApproachTargetVelocityX();
                AdvancePositionByAngle();
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_SET_END_FLAG:
                mStateCounter = mStateCounter - 1;
                if (mStateCounter == 0) {
                    gCourseEndFlags |= 0x100000;
                    mSequenceStep = KOOPA_JR_DEMO_FLAG_STEP_DONE;
                }
                break;
            case KOOPA_JR_DEMO_FLAG_STEP_DONE:
                break;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJrDemo::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    return TRUE;
}

void KoopaJrDemo::RefreshNodePositionsAfterDraw() {}

s32 KoopaJrDemo::TryInitOnCreate() {
    mIsInvisible = 0;
    u32 creationParam = mCreationParam;
    mKind = creationParam & 0xf;
    mFormIndex = (creationParam >> 4) & 1;
    mZoneId = (creationParam >> 20) & 0xff;
    if (TryCreateFittedHeap(gFormHeapSizes[mFormIndex], gProcessHeap) == 0) {
        return FALSE;
    }
    if (mFormIndex == 0) {
        if (IsNodeKindWorldFlagSet() != 0) {
            mIsInvisible = 1;
            mVisible = 0;
        }
    }
    mStartPosY = mPos.y;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    if (mFormIndex == 0) {
        mRotation.mAngleY = gFacingAngleY[mFacing];
    } else {
        mRotation.mAngleY = 0;
    }
    mUnk_518 = 0;
    mVisibilityAnimation.mAnimationObject->mFrame = mUnk_518;
    mMainTileContact.SetBoundsFromObject(this, &gZeroTileBoundsRecord, NULL, NULL, NULL);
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
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = 0x2000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mIsExecuteHoldSkipped = 1;
    mPendingReactions = 1;
    mHasCreatedObject = 0;
    mUnk_534 = 0;
    if (mFormIndex == 0) {
        SetCurrentFunc(&gDemoUntilPlayerNearFuncEntry);
    } else {
        SetCurrentFunc(&gFlagSequenceFuncEntry);
        Vector createPos(mPos);
        createPos.x += 0x20000;
        Process *createdProcess = CreateWithStartValues(PROCESS_KIND_PEACH_AND_SIGN, 1, &createPos, NULL, NULL, NULL);
        if (createdProcess != NULL) {
            mCreatedObjectId = createdProcess->mId;
            mCreatedObject = FindObjectById(mCreatedObjectId);
        }
    }
    if (mKind != KOOPA_JR_DEMO_KIND_CHOROTANK) {
        s32 zoneRect[4];
        FindZoneRectById(mZoneId & 0xff, zoneRect);
        gTileMapView->StoreScrollLimit((zoneRect[0] + zoneRect[2]) << 4 >> 16, 0);
    }
    return TRUE;
}

void KoopaJrDemo::NotifyEndRequested() {}

s32 KoopaJrDemo::Release() {
    return TRUE;
}

KoopaJrDemoFn gDemoUntilPlayerNearFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_UNTIL_PLAYER_NEAR);
KoopaJrDemoFn gDemoFallFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_FALL);
const s32 gFormHeapSizes[2] = {0xc0, 0xc0};
inline KoopaJrDemoFn KoopaJrDemo::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_UNTIL_PLAYER_NEAR ? &KoopaJrDemo::AdvanceUntilPlayerNear
           : use == HANDLER_ADVANCE_FALL            ? &KoopaJrDemo::AdvanceFall
           : use == HANDLER_ADVANCE_FLAG_SEQUENCE   ? &KoopaJrDemo::AdvanceFlagSequence
           : use == HANDLER_ADVANCE_REPLACE_TILES   ? &KoopaJrDemo::AdvanceReplaceTiles
           : use == HANDLER_ADVANCE_JUMP_FORWARD    ? &KoopaJrDemo::AdvanceJumpForward
           : use == HANDLER_ADVANCE_JUMP_SEQUENCE   ? &KoopaJrDemo::AdvanceJumpSequence
           : use == HANDLER_ADVANCE_ANIMATION_ONCE  ? &KoopaJrDemo::AdvanceAnimationOnce
                                                    : &KoopaJrDemo::AdvanceRotateToFacing;
}
KoopaJrDemoFn gAnimationOnceFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_ANIMATION_ONCE);
KoopaJrDemoFn gRotateToFacingFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_ROTATE_TO_FACING);
KoopaJrDemoFn gJumpSequenceFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_JUMP_SEQUENCE);
KoopaJrDemoFn gJumpForwardFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_JUMP_FORWARD);
KoopaJrDemoFn gReplaceTilesFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_REPLACE_TILES);
KoopaJrDemoFn gFlagSequenceFuncEntry = KoopaJrDemo::HandlerFor(HANDLER_ADVANCE_FLAG_SEQUENCE);
const TileBoundsRecord gZeroTileBoundsRecord = {0, 0, 0};
const s32 gTriggerDistances[] = {0x80, 0x80, 0x60, 0x90, 0x70, 0x80, 0x80, 0x80, 0x60};
ProcessKindRecord gKindRecord114 = {{CreateKind114, 0x72, 0x84}, LoadKoopaJrDemoAndPeachFiles};
