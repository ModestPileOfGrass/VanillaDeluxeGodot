#include "coop.h"  // PORT: coop
#include "ov013/tile_clear_switch.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "main/save_blocks.h"
#include "main/common.h"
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
#include "ov054/file_table_slot_image_oam_entries.h"
#include "main/screen_transition.h"
#include "main/main_oam_entries.h"
#include "ov000/course_scene.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov013/koopa_new.h"
#include "ov013/koopafire.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov040/peach_and_sign.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gTileClearSwitchRecord = {{CreateTileClearSwitch, 0x109, 0x9b}, 0};

static inline BOOL IsSlotPlayerGroupValue(u8 group) {
    return group == 1;
}

static inline BOOL IsTileClearSwitchFuncEqual(BOOL (TileClearSwitch::**firstFuncAddress)(s32),
                                              BOOL (TileClearSwitch::**secondFuncAddress)(s32)) {
    return *firstFuncAddress == *secondFuncAddress;
}

Process *CreateTileClearSwitch() {
    return new TileClearSwitch();
}

void FlagContacted(TileClearSwitch *owner, ReactiveObject *other) {
    if (IsSlotPlayerGroupValue(other->mGroup)) {
        if (owner->mUnk_4a6 == 0) {
            owner->mIsContacted = 1;
        }
    }
}

void NopTileClearSwitchUndersideContact(void *callbackArg) {}

void NopTileClearSwitchSideContact(void *callbackArg) {}

BOOL TileClearSwitch::SetCurrentFunc(BOOL (TileClearSwitch::*newFunc)(s32), s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(mCurrentFunc))(funcArgument);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_ENTER;
            (this->*(mCurrentFunc))(funcArgument);
        }
    }
    return TRUE;
}

BOOL TileClearSwitch::AdvanceReadKindUntilContact(s32 handlerArg) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mKind == 0x3ffff) {
            Process *foundObject = FindNextObjectOfKind(0x72, NULL);
            if (foundObject != NULL) {
                mFoundParam = FindObjectById(foundObject->mId)->mCreationParam;
                mKind = mFoundParam & 0xf;
                mUnk_484 = (mFoundParam >> 20) & 0xff;
            }
        }
        if (mIsContacted != 0) {
            mBounds.RemoveFromList();
            SetCurrentFunc(&TileClearSwitch::AdvanceContactThenEnterClear, 0);
            if (mKind == 0x3ffff) {
                mKind = TILE_CLEAR_SWITCH_KIND_ROW_RIGHT;
            }
        }
    }
    return TRUE;
}

BOOL TileClearSwitch::AdvanceContactThenEnterClear(s32 handlerArg) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        SlotPlayer *player = ((SlotPlayer *) coop_near_player());  // PORT: coop, the one who stands on it. Was GetObjectBySlot(0)
        player->mStompChainCount = 0;
        gSharedSlotIndex = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(FRAMES_PER_SECOND);
        mIsExecuteHoldSkipped = 1;
        player->StartGoalJumpFacingAim();
        mTimerEndCount = 1;
        mTimer = 2;
        mFlagIndex = mFirstFlagHandle - 1;
        StartSoundId(SE_OBJ_STEP_ON_SWITCH, &mPos);
        mBounds.InitWithBounds(this, -0x8000, 0x4000, 0x8000, 0, FlagContacted,
                               (BoundsContactFn) NopTileClearSwitchUndersideContact,
                               (BoundsContactFn) NopTileClearSwitchSideContact, 0, 0, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 0) {
            mTimerEndCount = mTimerEndCount + 1;
            if (mTimerEndCount >= 2) {
                WriteFlagAndFlagTimer(mFlagIndex & 0xff, 0, 1, 0, 0);
                SetCurrentFunc(&TileClearSwitch::AdvanceClearTilesAndCameraByStep, 0);
                Vector ownOffsetPoint(mPos);
                ownOffsetPoint.x = ownOffsetPoint.x - 0x40000;
                ownOffsetPoint.y = ownOffsetPoint.y - 0x40000;
                {
                    Vector firstPointCopy = ownOffsetPoint;
                    SetAimPosFromVector(&firstPointCopy);
                }
                ownOffsetPoint.x = mPos.x;
                ownOffsetPoint.y = mPos.y;
                ownOffsetPoint.z = mPos.z;
                ownOffsetPoint.x = ownOffsetPoint.x + 0x4000;
                {
                    Vector secondPointCopy = ownOffsetPoint;
                    SetMoveTargetPosFromVector(&secondPointCopy);
                }
            }
        }
    }
    return TRUE;
}

BOOL TileClearSwitch::ClearNextTileDown(u32 clearTotal) {
    gTileMapView->WriteTileValueFromTable((mClearPos.x >> 12), (-mClearPos.y >> 12), 0, 0);
    AddBreakTransientAndScore(mClearPos.x, mClearPos.y, 2, 1, 0, 3, 7);
    Vector burstPos(mClearPos);
    burstPos.x = burstPos.x + 0x8000;
    burstPos.y = burstPos.y - 0x8000;
    CreateEmitters121And122At(burstPos);
    mClearPos.y = mClearPos.y - 0x10000;
    mTilesCleared = mTilesCleared + 1;
    if (mTilesCleared >= clearTotal) {
        return TRUE;
    }
    return FALSE;
}

void TileClearSwitch::ClearTileRowRight() {
    for (s32 i = 0; i < 4; i++) {
        gTileMapView->WriteTileValueFromTable((mClearPos.x >> 12), (-mClearPos.y >> 12), 0, 0);
        AddBreakTransientAndScore(mClearPos.x, mClearPos.y, 2, 1, 0, 3, 4);
        Vector burstPos(mClearPos);
        burstPos.x = burstPos.x + 0x8000;
        burstPos.y = burstPos.y - 0x8000;
        CreateEmitters121And122At(burstPos);
        mClearPos.x = mClearPos.x + 0x10000;
    }
}

BOOL TileClearSwitch::AdvanceClearTilesAndCameraByStep(s32 handlerArg) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mTimerEndCount = 0;
        mTimer = 10;
        mLeftwardClearPos.x = mPos.x;
        mLeftwardClearPos.y = mPos.y;
        mLeftwardClearPos.z = mPos.z;
        mLeftwardClearPos.x = mLeftwardClearPos.x - 0x30000;
        if (mIsLeftwardRowAtOwnPos == 0) {
            mLeftwardClearPos.y = mLeftwardClearPos.y - 0x10000;
        }
        mStep = TILE_CLEAR_SWITCH_CLEAR_LEFTWARD_ROW;
        Vector *ownPosPtr = &mPos;
        mClearPos.x = ownPosPtr->x;
        mClearPos.y = ownPosPtr->y;
        mClearPos.z = ownPosPtr->z;
        mUnk_494 = mClearPos.x + 0x20000;
        mClearPos.x = mClearPos.x + 0x10000;
        mClearPos.y = mClearPos.y + 0x40000;
        if (mKind == TILE_CLEAR_SWITCH_KIND_ROW_RIGHT) {
            ((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mAdvanceRequested = 1;
        }
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        switch (mStep) {
            case TILE_CLEAR_SWITCH_CLEAR_LEFTWARD_ROW:
                mTimer = mTimer - 1;
                if (mTimer == 0) {
                    CreateEmitters121And122At(mLeftwardClearPos);
                    gTileMapView->WriteTileValueFromTable((mLeftwardClearPos.x >> 12), (-mLeftwardClearPos.y >> 12), 0,
                                                          0);
                    AddBreakTransientAndScore(mLeftwardClearPos.x, mLeftwardClearPos.y, 2, 1, 0, 3, 4);
                    mTimer = 5;
                    mLeftwardClearPos.x = mLeftwardClearPos.x - 0x10000;
                    mTimerEndCount = mTimerEndCount + 1;
                    if (mKind != TILE_CLEAR_SWITCH_KIND_ROW_RIGHT) {
                        if (mTimerEndCount >= 14) {
                            mTimer = 2 * FRAMES_PER_SECOND;
                            mStep = TILE_CLEAR_SWITCH_ZOOM_AT_DEFEAT;
                        }
                    } else if (mTimerEndCount >= 20) {
                        mTimer = 2 * FRAMES_PER_SECOND;
                        mStep = TILE_CLEAR_SWITCH_ZOOM_AT_DEFEAT;
                    }
                } else if (mTimerEndCount == 0 && mTimer == 9) {
                    StartZoomChange(0x1000, 20, 0, 0);
                }
                break;
            case TILE_CLEAR_SWITCH_ZOOM_AT_DEFEAT:
                if (GetDefeatProgress() == 2) {
                    if (mKind == TILE_CLEAR_SWITCH_KIND_ROW_RIGHT) {
                        Vector *firstFocusPlayerPosPtr = &((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPos;  // PORT: coop, was GetObjectBySlot(0)
                        Vector firstFocusPos;
                        firstFocusPos.x = firstFocusPlayerPosPtr->x;
                        firstFocusPos.y = firstFocusPlayerPosPtr->y;
                        firstFocusPos.z = firstFocusPlayerPosPtr->z;
                        firstFocusPos.x = firstFocusPos.x + 0x140000;
                        firstFocusPos.y = firstFocusPos.y + 0x30000;
                        gFocusCenterX = firstFocusPos.x;
                        gFocusCenterY = -firstFocusPos.y;
                        gViewScrollMode = 2;
                        StartZoomChange(0xc00, 240, 0, 0);
                    } else {
                        StartZoomChange(0xc00, 30, 0, 0);
                    }
                    ((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mStatusFlags |= PLAYER_FLAG_START_BOSS_KEY_GET;  // PORT: coop
                    mTimer = 80;
                    mStep = TILE_CLEAR_SWITCH_BRANCH_ON_END_FLAG;
                }
                break;
            case TILE_CLEAR_SWITCH_BRANCH_ON_END_FLAG: {
                if ((gCourseEndFlags & 0x80000) != 0) {
                    gCourseEndFlags = gCourseEndFlags | 0x20000;
                    if (mKind == TILE_CLEAR_SWITCH_KIND_ROW_RIGHT) {
                        Vector zeroPos(0, 0, 0);
                        mTilesCleared = zeroPos.x;
                        mStep = TILE_CLEAR_SWITCH_START_CLEARING;
                        mStepTimer = FRAMES_PER_SECOND;
                    } else if (IsNodeKindWorldFlagSet() != 0) {
                        mStep = TILE_CLEAR_SWITCH_UNTIL_END_FLAG_CLEARED;
                    } else {
                        mTilesCleared = 0;
                        mStep = TILE_CLEAR_SWITCH_START_CLEARING;
                        mStepTimer = 10;
                    }
                }
                break;
            }
            case TILE_CLEAR_SWITCH_START_CLEARING:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    if (mKind != TILE_CLEAR_SWITCH_KIND_ROW_RIGHT) {
                        mCameraGoalX = (gViewLeft[0] + 0xc0000) & 0xfff000;
                        mStepTimer = 68;
                        mTilesCleared = 0;
                        mStep = TILE_CLEAR_SWITCH_CLEAR_TILE_COLUMN;
                    } else {
                        gScrollTargetX = 0x70000;
                        Vector *secondFocusPlayerPosPtr = &((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPos;  // PORT: coop, was GetObjectBySlot(0)
                        Vector secondFocusPos;
                        secondFocusPos.x = secondFocusPlayerPosPtr->x;
                        secondFocusPos.y = secondFocusPlayerPosPtr->y;
                        secondFocusPos.z = secondFocusPlayerPosPtr->z;
                        secondFocusPos.y = secondFocusPos.y + 0x20000;
                        gFocusCenterX = secondFocusPos.x;
                        gFocusCenterY = -secondFocusPos.y;
                        gViewScrollMode = 2;
                        StartZoomChange(0x1000, 40, 0, 0);
                        gCourseSceneFlags = gCourseSceneFlags | COURSE_SCENE_FLAG_COUNTER_OFFSET;
                        mStepTimer = FRAMES_PER_SECOND;
                        mTilesCleared = 0;
                        mStep = TILE_CLEAR_SWITCH_CLEAR_ROW_RIGHT;
                    }
                }
                break;
            case TILE_CLEAR_SWITCH_CLEAR_TILE_COLUMN:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    if (mTilesCleared == 0) {
                        gCourseEndFlags = gCourseEndFlags | 0x4000000;
                        gCourseSceneFlags = gCourseSceneFlags | COURSE_SCENE_FLAG_COUNTER_OFFSET;
                    }
                    mStepTimer = 8;
                    u32 columnDone = 0;
                    switch (mKind) {
                        case TILE_CLEAR_SWITCH_KIND_COLUMN_FIRST:
                            columnDone = ClearNextTileDown(4);
                            break;
                        case TILE_CLEAR_SWITCH_KIND_COLUMN_SECOND:
                            columnDone = ClearNextTileDown(4);
                            break;
                        case TILE_CLEAR_SWITCH_KIND_ROW_RIGHT: {
                            Vector *objectPosPtr =
                                &((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mPos;
                            mClearPos.x = objectPosPtr->x;
                            mClearPos.y = objectPosPtr->y;
                            mClearPos.z = objectPosPtr->z;
                            mClearPos.x = mClearPos.x - 0x10000;
                            ClearTileRowRight();
                            mStep = TILE_CLEAR_SWITCH_CLEAR_ROW_RIGHT;
                            break;
                        }
                        default:
                            gCourseEndFlags = gCourseEndFlags | 0x10;
                            break;
                    }
                    if (columnDone != 0) {
                        mStep = TILE_CLEAR_SWITCH_ZOOM;
                        mStepTimer = 31;
                    }
                }
                break;
            case TILE_CLEAR_SWITCH_ZOOM:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    StartZoomChange(0x1000, 20, 0, 0);
                    gScrollTargetX = mCameraGoalX;
                    gHorizontalToTargetActive = 1;
                    mStepTimer = FRAMES_PER_SECOND / 2;
                    mStep = TILE_CLEAR_SWITCH_SET_END_FLAG;
                }
                break;
            case TILE_CLEAR_SWITCH_SET_END_FLAG:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    gCourseEndFlags = gCourseEndFlags | 0x40000;
                    mStep = TILE_CLEAR_SWITCH_UNTIL_VIEW_NEAR_GOAL;
                }
                break;
            case TILE_CLEAR_SWITCH_UNTIL_VIEW_NEAR_GOAL:
                if (gViewLeft[0] >= mCameraGoalX - 0x30000) {
                    gCourseEndFlags = gCourseEndFlags & ~0x40000;
                    mStep = TILE_CLEAR_SWITCH_UNTIL_VIEW_CLOSER;
                }
                break;
            case TILE_CLEAR_SWITCH_UNTIL_VIEW_CLOSER:
                if (gViewLeft[0] >= mCameraGoalX - 0x38000) {
                    gCourseEndFlags = gCourseEndFlags | 0x200000;
                    mStep = TILE_CLEAR_SWITCH_STORE_SCROLL_LIMITS;
                }
                break;
            case TILE_CLEAR_SWITCH_STORE_SCROLL_LIMITS:
                if (mCameraGoalX == gViewLeft[0]) {
                    gTileMapView->StoreScrollLimit((s16) (mCameraGoalX >> 12), SCROLL_LIMIT_KIND_LEFT);
                    gTileMapView->StoreScrollLimit((s16) ((mCameraGoalX >> 12) + 0x100), SCROLL_LIMIT_KIND_RIGHT);
                    gViewScrollMode = 1;
                    StartZoomChange(0xc00, 20, 0, 0);
                    mStep = TILE_CLEAR_SWITCH_UNTIL_END_FLAG_SET;
                    mStepTimer = 5 * FRAMES_PER_SECOND;
                }
                break;
            case TILE_CLEAR_SWITCH_UNTIL_END_FLAG_SET: {
                if ((gCourseEndFlags & 0x100000) != 0) {
                    gCourseEndFlags = gCourseEndFlags | 0x10;
                    mStep = TILE_CLEAR_SWITCH_DONE;
                }
                break;
            }
            case TILE_CLEAR_SWITCH_DONE:
                break;
            case TILE_CLEAR_SWITCH_UNTIL_END_FLAG_CLEARED:
                if ((gCourseEndFlags & 0x20000) == 0) {
                    mStepTimer = 90;
                    mStep = TILE_CLEAR_SWITCH_SET_PLACEMENT;
                }
                break;
            case TILE_CLEAR_SWITCH_SET_PLACEMENT:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    gScreenTransitionHolder.mScreenTransition.mPlacementKind =
                        TRANSITION_PLACEMENT_SLOT_TILE_BY_POWER;
                    gCourseEndFlags = gCourseEndFlags | 0x10;
                    mStep = TILE_CLEAR_SWITCH_DONE;
                }
                break;
            case TILE_CLEAR_SWITCH_CLEAR_ROW_RIGHT:
                mStepTimer = mStepTimer - 1;
                if (mStepTimer == 0) {
                    Vector *laterObjectPosPtr =
                        &((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mPos;
                    mClearPos.x = laterObjectPosPtr->x;
                    mClearPos.y = laterObjectPosPtr->y;
                    mClearPos.z = laterObjectPosPtr->z;
                    mClearPos.x = mClearPos.x - 0x20000;
                    ClearTileRowRight();
                    mStep = TILE_CLEAR_SWITCH_REQUEST_PEACH_ADVANCE;
                }
                break;
            case TILE_CLEAR_SWITCH_REQUEST_PEACH_ADVANCE:
                ((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, 0))->mAdvanceRequested = 1;
                mStep = TILE_CLEAR_SWITCH_IDLE_AFTER_REQUEST;
                break;
            case TILE_CLEAR_SWITCH_IDLE_AFTER_REQUEST:
                break;
        }
    }
    return TRUE;
}

void TileClearSwitch::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL TileClearSwitch::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mBounds.RefreshBounds();
    return TRUE;
}

s32 TileClearSwitch::TryInitOnCreate() {
    mIsLeftwardRowAtOwnPos = mCreationParam & 1;
    mPos.x = mPos.x + 0x8000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBounds.InitWithBounds(this, -0x8000, 0x10000, 0x10000, 0, FlagContacted,
                           (BoundsContactFn) NopTileClearSwitchUndersideContact,
                           (BoundsContactFn) NopTileClearSwitchSideContact, 0, 0, 0);
    mBounds.AddToList();
    mIsContacted = 0;
    mTimerEndCount = 0;
    mKind = 0x3ffff;
    SetCurrentFunc(&TileClearSwitch::AdvanceReadKindUntilContact, 0);
    mIsExecuteHoldSkipped = 1;
    mPendingReactions = 1;
    return 1;
}

s32 TileClearSwitch::DrawObject() {
    RotationCenter drawOffset;
    BOOL (TileClearSwitch::*clearHandler)(s32) = &TileClearSwitch::AdvanceClearTilesAndCameraByStep;
    if (IsTileClearSwitchFuncEqual(&mCurrentFunc, &clearHandler) == 0) {
        Rotation angles = mRotation;
        PlaneVector scalePair;
        scalePair.mX = 0x1000;
        scalePair.mY = 0x1000;
        drawOffset.mCenterX = 0;
        drawOffset.mCenterY = -8;
        AddMainOamEntriesScrolled(gImageIndexOamEntries[gDrawEntryIndices[mTimerEndCount]], mPos.x, mPos.y, 0, 0, 0,
                                  &scalePair, angles.mAngleZ, &drawOffset, 0);
    }
    return 1;
}

const u16 gDrawEntryIndices[3] = {9, 0xa, 0xb};

s32 TileClearSwitch::Release() {
    mBounds.RemoveFromList();
    return 1;
}
