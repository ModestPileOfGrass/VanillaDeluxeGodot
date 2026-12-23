#include "coop.h"  // PORT: coop
#include "ov040/peach_and_sign.h"
#include "main/save_blocks.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "main/common.h"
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
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/smoothed_value.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/course_scene.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair[2] = {1, 2};
const TileBoundsRecord gPeachAndSignBoundsRecord = {0, 0, 0};
ProcessKindRecord gPeachAndSignRecord = {{CreatePeachAndSign, 0x73, 0x85}, LoadPeachFilesAndW3SignAndW6Sign};

Process *CreatePeachAndSign(void) {
    return new PeachAndSign();
}

BOOL LoadPeachFilesAndW3SignAndW6Sign(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PEACH_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PEACH_NSBCA, 0);
    if (gSaveCache.mWorldIndex == 1) {
        AcquireHeapFileInActiveSlots(FILE_ENEMY_W3_SIGN_NSBMD, 0);
    } else if (gSaveCache.mWorldIndex == 4) {
        AcquireHeapFileInActiveSlots(FILE_ENEMY_W6_SIGN_NSBMD, 0);
    }
    return TRUE;
}

s32 PeachAndSign::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_PEACH_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_PEACH_NSBCA);
    if (mPeachNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
        return 0;
    }
    if (gSaveCache.mWorldIndex == 1) {
        if (mW3SignOrW6SignNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W3_SIGN_NSBMD), 0, 0) == 0) {
            return 0;
        }
    } else if (gSaveCache.mWorldIndex == 4) {
        if (mW3SignOrW6SignNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W6_SIGN_NSBMD), 0, 0) == 0) {
            return 0;
        }
    }
    return 1;
}

BOOL PeachAndSign::SetCurrentFunc(PeachAndSignFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_ENTER;
            (this->*mCurrentFunc)(funcArgument);
        }
    }
    return TRUE;
}

BOOL PeachAndSign::AdvanceOhCryThenFlipSign(s32 argument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mPeachNsbmdAndNsbca.StartAnimation(2, 0, 0x1000, 0);
        mStep = PEACH_AND_SIGN_OH_CRY_STEP_WAIT_OH_FLAG;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        switch (mStep) {
            case PEACH_AND_SIGN_OH_CRY_STEP_WAIT_OH_FLAG:
                if ((gCourseEndFlags & 0x200000) != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(3, 0x40000000, 0x1000, 0);
                    StartSoundId(SE_VOC_JRDM_PEACH_OH, &mPos);
                    mStep = PEACH_AND_SIGN_OH_CRY_STEP_WAIT_CRY_FLAG;
                }
                break;
            case PEACH_AND_SIGN_OH_CRY_STEP_WAIT_CRY_FLAG:
                if ((gCourseEndFlags & 0x800000) != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(4, 0x40000000, 0x1000, 0);
                    mRotation.mAngleY = ANGLE_QUARTER_TURN;
                    mVelocity.x = 0x2000;
                    mVelocity.y = 0;
                    mStep = PEACH_AND_SIGN_OH_CRY_STEP_CRY_ANIMATION;
                    StartSoundId(SE_VOC_JRDM_PEACH_CRY, &mPos);
                    gCourseEndFlags |= 0x40000;
                }
                break;
            case PEACH_AND_SIGN_OH_CRY_STEP_CRY_ANIMATION:
                if (mPeachNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
                    mUnk_564 = 30;
                    mStep = PEACH_AND_SIGN_OH_CRY_STEP_FLIP_SIGN;
                } else if (((u32) (mPeachNsbmdAndNsbca.mFrameIndexCounter.mFramePosition << 4) >> 16) >= 8) {
                    mRotation.mAngleY = mRotation.mAngleY - 0x200;
                    if (mRotation.mAngleY < 0x3000) {
                        mRotation.mAngleY = 0x3000;
                    }
                }
                ApproachTargetVelocityX();
                AdvancePositionByAngle();
                break;
            case PEACH_AND_SIGN_OH_CRY_STEP_FLIP_SIGN:
                if (gSaveCache.mWorldIndex == 1 || gSaveCache.mWorldIndex == 4) {
                    if (((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPower == SLOT_PLAYER_STATE_POWER_TINY) {  // PORT: coop, was GetObjectBySlot(0)
                        if (mUnk_564 == 0) {
                            if (*(u16 *) &mW3SignOrW6SignRotation.mAngleY != ANGLE_HALF_TURN) {
                                mW3SignOrW6SignRotation.mAngleY = mW3SignOrW6SignRotation.mAngleY + 0x800;
                            }
                        } else {
                            mUnk_564 = mUnk_564 - 1;
                            if (mUnk_564 == 0) {
                                CreateEmitterAt(225, &mW3SignOrW6SignPos);
                                StartSoundId(SE_OBJ_BOARD_REVERSE, &mW3SignOrW6SignPos);
                            }
                        }
                    }
                }
                ApproachTargetVelocityX();
                AdvancePositionByAngle();
                break;
        }
        mPeachNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL PeachAndSign::AdvanceOhCryFallThankYouAndKiss(s32 argument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mPeachNsbmdAndNsbca.StartAnimation(2, 0, 0x1000, 0);
        mStep = PEACH_AND_SIGN_FALL_ADVANCE_OH;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        switch (mStep) {
            case PEACH_AND_SIGN_FALL_ADVANCE_OH:
                if (mAdvanceRequested != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(3, 0x40000000, 0x1000, 0);
                    StartSoundId(SE_VOC_JRDM_PEACH_OH, &mPos);
                    mAdvanceRequested = 0;
                    mStep = PEACH_AND_SIGN_FALL_ADVANCE_CRY;
                }
                break;
            case PEACH_AND_SIGN_FALL_ADVANCE_CRY:
                if (mAdvanceRequested != 0) {
                    StartSoundId(SE_VOC_JRDM_PEACH_CRY, &mPos);
                    mPeachNsbmdAndNsbca.StartAnimation(1, 0x40000000, 0x1000, 0);
                    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
                    mAdvanceRequested = 0;
                    mStep = PEACH_AND_SIGN_FALL_ADVANCE_ANIMATION;
                }
                break;
            case PEACH_AND_SIGN_FALL_ADVANCE_ANIMATION:
                if (mAdvanceRequested != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
                    mAdvanceRequested = 0;
                    mStep = PEACH_AND_SIGN_FALL_TURN_TO_ANGLE;
                }
                break;
            case PEACH_AND_SIGN_FALL_TURN_TO_ANGLE:
                mRotation.mAngleY = mRotation.mAngleY - 0x80;
                if (mRotation.mAngleY == -0x4980) {
                    mStep = PEACH_AND_SIGN_FALL_FACE_SLOT_OBJECT;
                }
                break;
            case PEACH_AND_SIGN_FALL_FACE_SLOT_OBJECT:
                if (mAdvanceRequested != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(6, 0, 0x1000, 0);
                    mRotation.mAngleY = ANGLE_EIGHTH_TURN;
                    mAdvanceRequested = 0;
                    mStep = PEACH_AND_SIGN_FALL_DECREASE_ANGLE_Y;
                } else {
                    Vector *slotZeroObjectPos = &((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPos;  // PORT: coop, was GetObjectBySlot(0)
                    Vector argument;
                    argument.x = slotZeroObjectPos->x;
                    argument.y = slotZeroObjectPos->y;
                    argument.z = slotZeroObjectPos->z;
                    s32 angle = ComputeAngleFromComponents(argument.x - mPos.x, -(argument.y - mPos.y));
                    if (angle >= 0) {
                        angle = 0;
                    }
                    if (angle <= -0x4000) {
                        angle = -0x4000;
                    }
                    mRotation.mAngleY = angle - 0x2000;
                }
                break;
            case PEACH_AND_SIGN_FALL_DECREASE_ANGLE_Y:
                if (mAdvanceRequested != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(6, 0x40000000, 0x1000, 0);
                    StartSeqUnlessCurrent(BGM_KUPPACLEAR_DEMO, 0);
                    gCourseEndFlags |= 0x1000000;
                    mStep = PEACH_AND_SIGN_FALL_ANIMATION_THEN_FALL;
                } else if (mRotation.mAngleY != 0) {
                    mRotation.mAngleY = mRotation.mAngleY - 0x40;
                }
                break;
            case PEACH_AND_SIGN_FALL_ANIMATION_THEN_FALL:
                if (mPeachNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(7, 0, 0x1000, 0);
                    Vector *slotZeroObjectPos = &((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPos;  // PORT: coop, was GetObjectBySlot(0)
                    Vector argument;
                    argument.x = slotZeroObjectPos->x;
                    argument.y = slotZeroObjectPos->y;
                    argument.z = slotZeroObjectPos->z;
                    gFocusCenterX = argument.x;
                    argument.y = argument.y + 0x28000;
                    gFocusCenterY = -argument.y;
                    gViewScrollMode = 2;
                    StartZoomChange(0x800, 0xa0, 0, 0);
                    mVelocity.y = -0xc00;
                    mAdvanceRequested = 0;
                    mFirstFallEmitterEntry = 0;
                    mSecondFallEmitterEntry = 0;
                    mUnk_550 = 0;
                    mStep = PEACH_AND_SIGN_FALL_UNTIL_LANDING;
                }
                break;
            case PEACH_AND_SIGN_FALL_UNTIL_LANDING:
                mFirstFallEmitterEntry =
                    KeepOrCreateSecondEmitterEntry(mFirstFallEmitterEntry, 32, mPos, NULL, NULL, NULL, NULL);
                mSecondFallEmitterEntry =
                    KeepOrCreateSecondEmitterEntry(mSecondFallEmitterEntry, 33, mPos, NULL, NULL, NULL, NULL);
                AdvancePositionByAngle();
                if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(8, 0x40000000, 0x1000, 0);
                    mVelocity.y = 0;
                    mStep = PEACH_AND_SIGN_FALL_LAND_ANIMATION_END;
                }
                break;
            case PEACH_AND_SIGN_FALL_LAND_ANIMATION_END:
                if (mPeachNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
                    mPeachNsbmdAndNsbca.StartAnimation(9, 0, 0x1000, 0);
                    mUnk_564 = 10;
                    mStep = PEACH_AND_SIGN_FALL_LANDED_COUNT_DOWN;
                }
                break;
            case PEACH_AND_SIGN_FALL_LANDED_COUNT_DOWN:
                mUnk_564 = mUnk_564 - 1;
                if (mUnk_564 == 0) {
                    gCourseEndFlags &= ~0x1000000;
                    mUnk_564 = 50;
                    mStep = PEACH_AND_SIGN_FALL_TURN_AND_SHIFT;
                }
                break;
            case PEACH_AND_SIGN_FALL_TURN_AND_SHIFT:
                if (mUnk_564 == 0) {
                    mRotation.mAngleY = mRotation.mAngleY + 0x200;
                    mPos.x = mPos.x + 0x200;
                    if (mRotation.mAngleY == ANGLE_QUARTER_TURN) {
                        mUnk_564 = 24;
                        mStep = PEACH_AND_SIGN_FALL_THANK_YOU_VOICE;
                    }
                } else {
                    mUnk_564 = mUnk_564 - 1;
                }
                break;
            case PEACH_AND_SIGN_FALL_THANK_YOU_VOICE:
                mUnk_564 = mUnk_564 - 1;
                if (mUnk_564 == 0) {
                    StartSoundId(SE_VOC_P_THANK_YOU, &mPos);
                    mUnk_564 = 70;
                    mStep = PEACH_AND_SIGN_FALL_FADE_OUT;
                }
                break;
            case PEACH_AND_SIGN_FALL_FADE_OUT:
                mUnk_564 = mUnk_564 - 1;
                if (mUnk_564 == 0) {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[0] = 0;
                    gScreenTransitionHolder.mScreenTransition.mPlacementKind =
                        TRANSITION_PLACEMENT_SLOT_OBJECT_OFFSET;
                    gTransitionFrameCountOverride = 100;
                    gScreenTransitionHolder.mScreenTransition.RequestFadeOutBothSlots();
                    mUnk_564 = 75;
                    mUnk_566 = 5;
                    mStep = PEACH_AND_SIGN_FALL_KISS;
                    StartSoundId(SE_SYS_WIPE_1, &mPos);
                } else if (mUnk_564 == 30) {
                    gCourseEndFlags |= 0x8000000;
                }
                break;
            case PEACH_AND_SIGN_FALL_KISS:
                mUnk_564 = mUnk_564 - 1;
                if (mUnk_564 == 0) {
                    gScreenTransitionHolder.mScreenTransition.mSkipLevelStep = 1;
                    if (((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPower == 0) {  // PORT: coop, was GetObjectBySlot(0)
                        mPeachNsbmdAndNsbca.StartAnimation(11, 0x40000000, 0x1000, 0);
                    } else {
                        mPeachNsbmdAndNsbca.StartAnimation(10, 0x40000000, 0x1000, 0);
                    }
                    mUnk_566 = 0;
                    mStep = PEACH_AND_SIGN_FALL_KISS_FRAMES;
                }
                break;
            case PEACH_AND_SIGN_FALL_KISS_FRAMES:
                mUnk_566 = mUnk_566 + 1;
                if (mUnk_566 == 91) {
                    StartSoundId(SE_VOC_M_HOEE, &mPos);
                    mUnk_564 = 0;
                    mStep = PEACH_AND_SIGN_FALL_SECOND_WIPE;
                } else if (mUnk_566 == 71) {
                    gCourseEndFlags |= 0x2000000;
                    StartSoundId(SE_PLY_KISS, &mPos);
                }
                break;
            case PEACH_AND_SIGN_FALL_SECOND_WIPE:
                mUnk_564 = mUnk_564 + 1;
                if (mUnk_564 == 41) {
                    gScreenTransitionHolder.mScreenTransition.mSkipLevelStep = 0;
                    mUnk_564 = 88;
                    StartSoundId(SE_SYS_WIPE_2, &mPos);
                    mStep = PEACH_AND_SIGN_FALL_SET_COURSE_END_FLAG;
                }
                break;
            case PEACH_AND_SIGN_FALL_SET_COURSE_END_FLAG:
                mUnk_564 = mUnk_564 - 1;
                if (mUnk_564 == 0) {
                    gCourseEndFlags |= 0x10;
                    mStep = PEACH_AND_SIGN_FALL_DONE;
                }
                break;
            case PEACH_AND_SIGN_FALL_DONE:
                break;
        }
        if (mStep != PEACH_AND_SIGN_FALL_DECREASE_ANGLE_Y) {
            mPeachNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL PeachAndSign::AdvanceFlipSignAfterRequest(s32 argument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mStep = PEACH_AND_SIGN_FLIP_STEP_WAIT_ADVANCE;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        switch (mStep) {
            case PEACH_AND_SIGN_FLIP_STEP_WAIT_ADVANCE:
                if (mAdvanceRequested != 0) {
                    mUnk_564 = 125;
                    mStep = PEACH_AND_SIGN_FLIP_STEP_FLIP_SIGN;
                }
                break;
            case PEACH_AND_SIGN_FLIP_STEP_FLIP_SIGN:
                if (gSaveCache.mWorldIndex == 1 || gSaveCache.mWorldIndex == 4) {
                    if (((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mPower == SLOT_PLAYER_STATE_POWER_TINY) {  // PORT: coop, was GetObjectBySlot(0)
                        if (mUnk_564 == 0) {
                            if (*(u16 *) &mW3SignOrW6SignRotation.mAngleY != ANGLE_HALF_TURN) {
                                mW3SignOrW6SignRotation.mAngleY = mW3SignOrW6SignRotation.mAngleY + 0x800;
                            }
                        } else {
                            mUnk_564 = mUnk_564 - 1;
                            if (mUnk_564 == 0) {
                                CreateEmitterAt(225, &mW3SignOrW6SignPos);
                                StartSoundId(SE_OBJ_BOARD_REVERSE, &mW3SignOrW6SignPos);
                            }
                        }
                    }
                }
                break;
        }
    }
    return TRUE;
}

void PeachAndSign::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL PeachAndSign::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    return TRUE;
}

s32 PeachAndSign::TryInitOnCreate() {
    if (TryCreateFittedHeap(160, gProcessHeap) == 0) {
        return 0;
    }
    mEndBoundsSize.mX = 32;
    mEndBoundsSize.mY = 32;
    mBoundsOffset.mX = -128;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 192;
    mViewBoundsSize.mY = 64;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0xc0000;
    mW3SignOrW6SignPos.x = mPos.x;
    mW3SignOrW6SignPos.y = mPos.y;
    mW3SignOrW6SignPos.z = mPos.z;
    mW3SignOrW6SignPos.x = mW3SignOrW6SignPos.x + 0x20000;
    mW3SignOrW6SignPos.z = 0;
    mAdvanceRequested = 0;
    mIsExecuteHoldSkipped = 1;
    mPendingReactions = 1;
    mMainTileContact.SetBoundsFromObject(this, &gPeachAndSignBoundsRecord, 0, 0, 0);
    if (gSaveCache.mWorldIndex == 1 || gSaveCache.mWorldIndex == 4) {
        if (IsNodeKindWorldFlagSet() == 0) {
            if ((mCreationParam & 1) != 0) {
                SetCurrentFunc(&PeachAndSign::AdvanceOhCryThenFlipSign, 0);
            } else {
                SetCurrentFunc(&PeachAndSign::AdvanceOhCryFallThankYouAndKiss, 0);
            }
            mIsPeachShown = 1;
        } else {
            SetCurrentFunc(&PeachAndSign::AdvanceFlipSignAfterRequest, 0);
            mIsPeachShown = 0;
        }
    } else {
        if ((mCreationParam & 1) != 0) {
            SetCurrentFunc(&PeachAndSign::AdvanceOhCryThenFlipSign, 0);
        } else {
            SetCurrentFunc(&PeachAndSign::AdvanceOhCryFallThankYouAndKiss, 0);
        }
        mIsPeachShown = 1;
    }
    return 1;
}

s32 PeachAndSign::DrawObject() {
    if (mIsPeachShown != 0) {
        Vector drawPos(mPos);
        Rotation drawRotation(mRotation);
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
        mPeachNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
        mPeachNsbmdAndNsbca.DrawWithScale(&mScale);
    }
    if (gSaveCache.mWorldIndex == 1 || gSaveCache.mWorldIndex == 4) {
        WriteTranslationMatrix(&gScratchMatrix, mW3SignOrW6SignPos.x, mW3SignOrW6SignPos.y, mW3SignOrW6SignPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, mW3SignOrW6SignRotation.mAngleX, mW3SignOrW6SignRotation.mAngleY,
                           mW3SignOrW6SignRotation.mAngleZ);
        mW3SignOrW6SignNsbmd.mDrawMatrix = gScratchMatrix;
        mW3SignOrW6SignNsbmd.DrawWithScale(&mScale);
    }
    return 1;
}
