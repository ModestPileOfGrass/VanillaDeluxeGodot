#include "ov043/pot_koopa_jr.h"
#include "fixed12.h"
#include "ov040/peach_and_sign.h"
#include "main/sound_requests.h"
#include "ov043/common.h"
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
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/rect_records.h"
#include "main/emitter_managers.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "matrix_4x3_basic_2.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "timing.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Values of mStep in AdvanceTiltBonesUntilPlayerNear.
#define POT_KOOPA_JR_TILT_STEP_UNTIL_PLAYER_NEAR 0
#define POT_KOOPA_JR_TILT_STEP_FINISH_TILT 1

Process *CreatePotKoopaJr(void) {
    return new PotKoopaJr();
}

BOOL LoadPotKoopaJrFiles(void) {
    AcquireBufferFileInActiveSlots(FILE_ENEMY_POT_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_POT_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_JR_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_JR_NSBVA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_DEMO_LAST_NSBCA, 0);
    LoadThirdKindFiles();
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE1_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE2_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE3_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE4_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE5_NSBMD, 0);
    LoadKoopaJrFilesAndObjVramFiles();
    return TRUE;
}

BOOL PotKoopaJr::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *potModelFileData = FindSlotFileData(FILE_ENEMY_POT_NSBMD);
    NNSG3dResFileHeader *potAnimationFileData = FindSlotFileData(FILE_ENEMY_POT_NSBCA);
    if (mPotModel.TryInitModelAndAnm(potModelFileData, potAnimationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *koopaJrModelFileData = FindSlotFileData(FILE_ENEMY_KOOPA_JR_NSBMD);
    NNSG3dResFileHeader *koopaJrAnimationFileData = FindSlotFileData(FILE_ENEMY_KOOPAJR_DEMO_LAST_NSBCA);
    if (mKoopaJrModel.TryInitModelAndAnm(koopaJrModelFileData, koopaJrAnimationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *koopaJrNsbvaFileData = FindSlotFileData(FILE_ENEMY_KOOPA_JR_NSBVA);
    if (((AnimationHolder *) &mKoopaJrNsbva)
            ->InitAnimationObject(&mKoopaJrModel.mRenderObject, koopaJrNsbvaFileData, 0, NULL) == 0) {
        return FALSE;
    }
    u32 boneFileIds[5] = {0x4d3, 0x4d4, 0x4d5, 0x4d6, 0x4d7};
    for (s32 i = 0; i < 5; i++) {
        if (mBoneModels[i].InitModelRenderObject(FindSlotFileData(boneFileIds[i]), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

const TileBoundsRecord gTopBounds = {0, 0, -0x8000};
ProcessKindRecord gKindRecord116 = {{CreatePotKoopaJr, 0x74, 0x86}, LoadPotKoopaJrFiles};
const s16 gTiltAmplitude[4] = {0x400, 0x400, 0x200, 0};
const u8 gTiltTimers[4] = {4, 4, 3, 0};
const s16 gTiltCenterAngle[4] = {0, 0, 0x4000, 0};
const s32 gBoneStartOffset[7][3] = {{0x2c000, 0x8000, 0x30000}, {0x1c000, 0x4000, 0x20000}, {0x20000, 0x10000, 0x10000},
                                    {0x18000, 0x8000, 0},       {0x10000, 0x8000, 0x30000}, {0x4000, 0x4000, 0x10000},
                                    {0xc000, 0x8000, 0}};
const s16 gBoneStartRotation[7][3] = {{0, -0x2000, 0}, {0, -0x2000, 0}, {0x4000, -0x4000, 0}, {0, -0x2000, 0},
                                      {0, -0x2000, 0}, {0, -0x2000, 0}, {0, -0x2000, 0}};
const s32 gBonePeakHeight[7] = {0x60000, 0x4c000, 0x50000, 0x38000, 0x40000, 0x34000, 0x48000};

BOOL PotKoopaJr::SetCurrentFunc(PotKoopaJrFn newFunc, s32 funcArgument) {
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

BOOL PotKoopaJr::AdvanceTiltBonesUntilPlayerNear(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mPotModel.StartAnimation(1, 0x40000000, 0x800, 0);
        mKoopaJrModel.StartAnimation(5, 0, 0x800, 0);
        mTiltCount = 0;
        mTimer = 1;
        mTiltIndex = 0;
        mPrevTiltIndex = 7;
        mStep = POT_KOOPA_JR_TILT_STEP_UNTIL_PLAYER_NEAR;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mStep == POT_KOOPA_JR_TILT_STEP_UNTIL_PLAYER_NEAR) {
            s32 horizontalOffset;
            s32 verticalOffset;
            SlotPlayer *nearestPlayerPtr = FindNearestSlotObject(&horizontalOffset, &verticalOffset);
            s32 horizontalDistance = horizontalOffset;
            if (horizontalDistance < 0) {
                horizontalDistance = -horizontalDistance;
            }
            if (horizontalDistance <= 160) {
                nearestPlayerPtr->mActionFlags = nearestPlayerPtr->mActionFlags | PLAYER_FLAG_INPUT_CLEARED;
                nearestPlayerPtr->mMoveSpeed = 0;
                if ((nearestPlayerPtr->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                    nearestPlayerPtr->mExtraFlags = nearestPlayerPtr->mExtraFlags | PLAYER_FLAG_FROM_POT_KOOPA_JR;
                    nearestPlayerPtr->StartGoalJumpSurpriseOrFacingZero(1);
                    gCourseGateFlags = gCourseGateFlags | 1;
                    StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
                    gTimeRemainingGateFlags = gTimeRemainingGateFlags | 0x10;
                    gCourseSceneFlags = gCourseSceneFlags | COURSE_SCENE_FLAG_COUNTER_OFFSET;
                    s32 zoneRect[4];
                    FindZoneRectById(0, zoneRect);
                    s32 rightEdge = zoneRect[0] + zoneRect[2];
                    gTileMapView->StoreScrollLimit((zoneRect[0] << 4) >> 16, 1);
                    gTileMapView->StoreScrollLimit((rightEdge << 4) >> 16, 0);
                    mStep = POT_KOOPA_JR_TILT_STEP_FINISH_TILT;
                }
            }
        }
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            if (mTiltIndex == 0) {
                mTimer = gTiltTimers[mTiltIndex];
                if ((mTiltCount & 1) == 0) {
                    mBoneRotations[mTiltIndex].mAngleX = gTiltCenterAngle[mTiltIndex] + gTiltAmplitude[mTiltIndex];
                } else {
                    mBoneRotations[mTiltIndex].mAngleX = gTiltCenterAngle[mTiltIndex] - gTiltAmplitude[mTiltIndex];
                }
                mTiltCount = mTiltCount + 1;
                if (mTiltCount == gTiltCounts[mTiltIndex]) {
                    mBoneRotations[mTiltIndex].mAngleX = gTiltCenterAngle[mTiltIndex];
                    mTiltCount = 99;
                }
            } else {
                mTiltCount = 99;
            }
            if (mTiltCount == 99) {
                if (mStep == POT_KOOPA_JR_TILT_STEP_UNTIL_PLAYER_NEAR) {
                    mTiltCount = 0;
                    mTimer = FRAMES_PER_SECOND;
                    mTiltIndex = AdvanceRandomAndSetCaller() & 3;
                    if ((mTiltIndex == 0 || mTiltIndex == 2) && mTiltIndex == mPrevTiltIndex) {
                        mTiltIndex = AdvanceRandomAndSetCaller() & 3;
                    }
                    mPrevTiltIndex = mTiltIndex;
                } else {
                    ((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mAdvanceRequested = 1;
                    SetCurrentFunc(&PotKoopaJr::AdvanceAnimationBeforeFlyBones, 0);
                    gIsEntryObjectsSkipped = 1;
                }
            }
        } else if (mStep != POT_KOOPA_JR_TILT_STEP_UNTIL_PLAYER_NEAR) {
            if (mTiltIndex != 0) {
                mTimer = 1;
            }
        }
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
        mFirstEmitterEntry = KeepOrCreateSecondEmitterEntry(mFirstEmitterEntry, 37, mPos, NULL, NULL, NULL, NULL);
        mSecondEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondEmitterEntry, 38, mPos, NULL, NULL, NULL, NULL);
    }
    return TRUE;
}

BOOL PotKoopaJr::AdvanceAnimationBeforeFlyBones(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mKoopaJrModel.StartAnimation(0, 0x40000000, 0x800, 0);
        mUnk_ac6 = 20;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mUnk_ac6 = mUnk_ac6 - 1;
        if (mUnk_ac6 == 0) {
            StartSoundId(SE_EMY_KPJR_LAUGH, &mPos);
        }
        if (mKoopaJrModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&PotKoopaJr::AdvanceFlyBones, 0);
        }
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
        mFirstEmitterEntry = KeepOrCreateSecondEmitterEntry(mFirstEmitterEntry, 37, mPos, NULL, NULL, NULL, NULL);
        mSecondEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondEmitterEntry, 38, mPos, NULL, NULL, NULL, NULL);
    }
    return TRUE;
}

const u8 gBoneModelIndex[8] = {2, 0, 4, 0, 1, 3, 1, 0};

BOOL PotKoopaJr::AdvanceFlyBones(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mKoopaJrModel.StartAnimation(1, 0x40000000, 0x800, 0);
        mBoneTarget.x = mPos.x;
        mBoneTarget.y = mPos.y;
        mBoneTarget.z = mPos.z;
        mBoneTarget.y = mBoneTarget.y + 0x10000;
        for (s32 i = 0; i < 7; i++) {
            mBoneParabolas.ResetParabola(&mBoneTarget, &mBonePositions[i], i, gBonePeakHeight[i],
                                         gBoneFrameCounts[i] + 10);
        }
        mStateCounter = 30;
        mUnk_ac6 = 0;
        mNodeEmitterFrames = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mStateCounter == 0) {
            for (s32 i = 0; i < 7; i++) {
                mBoneParabolas.AdvanceParabola(&mBonePositions[i], i);
                if (i == 0 || i == 2) {
                    mBoneRotations[i].mAngleY = mBoneRotations[i].mAngleY + 0x400;
                }
            }
        }
        if (mKoopaJrModel.mFrameIndexCounter.IsAtEnd() != 0) {
            mBonesShown = 0;
            SetCurrentFunc(&PotKoopaJr::AdvanceRotateToFirstAngle, 0);
        } else if ((u16) (mKoopaJrModel.mFrameIndexCounter.mFramePosition >> 12) == 18) {
            mStateCounter = 0;
            if (mUnk_ac6 == 0) {
                StartSoundId(SE_EMY_KPJR_THROW_V, &mPos);
                StartSoundId(SE_EMY_KPJR_THROW, &mKoopaJrPos);
                mUnk_ac6 = 1;
            }
        }
        u16 frameIndex = mKoopaJrModel.mFrameIndexCounter.mFramePosition >> 12;
        if (frameIndex >= 40) {
            if (frameIndex == 40) {
                StartSoundId(SE_OBJ_HONE_IN_TSUBO, &mPos);
                CreateSecondEmitterAt(35, mPos);
                CreateSecondEmitterAt(36, mPos);
            }
            mPotModel.mFrameIndexCounter.AdvanceFrame();
        } else {
            mFirstEmitterEntry = KeepOrCreateSecondEmitterEntry(mFirstEmitterEntry, 37, mPos, NULL, NULL, NULL, NULL);
            mSecondEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondEmitterEntry, 38, mPos, NULL, NULL, NULL, NULL);
        }
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL PotKoopaJr::AdvanceRotateToFirstAngle(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mStateCounter = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mKoopaJrRotation.mAngleY = mKoopaJrRotation.mAngleY + gRotateYawPerCallByFacing[0];
        if (mKoopaJrRotation.mAngleY == gFacingAngleY[0]) {
            SetCurrentFunc(&PotKoopaJr::AdvancePotSequence, 0);
        }
        mPotModel.mFrameIndexCounter.AdvanceFrame();
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
        mNodeEmitterEntry =
            KeepOrCreateSecondEmitterEntry(mNodeEmitterEntry, 16, mNodePosition, NULL, NULL, NULL, NULL);
        mNodeEmitterFrames = mNodeEmitterFrames + 1;
    }
    return TRUE;
}

BOOL PotKoopaJr::AdvancePotSequence(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mPotModel.StartAnimation(0, 0x40000000, 0x800, 0);
        mKoopaJrModel.StartAnimation(6, 0, 0x800, 0);
        StartSoundId(SE_PLY_JUMPDAI, &mPos);
        mStateCounter = 0;
        mStep = POT_KOOPA_JR_POT_SOUND_THEN_ANIMATION;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        switch (mStep) {
            case POT_KOOPA_JR_POT_SOUND_THEN_ANIMATION: {
                u16 frameIndex = mPotModel.mFrameIndexCounter.mFramePosition >> 12;
                if (frameIndex == 10) {
                    StartSoundId(SE_OBJ_TSUBO_GOTOGOTO, &mPos);
                } else if (frameIndex == 27) {
                    mPotModel.StartAnimation(1, 0, 0x800, 0);
                    mStateCounter = 0;
                    mStep = POT_KOOPA_JR_POT_COUNT_RESTARTS;
                }
                break;
            }
            case POT_KOOPA_JR_POT_COUNT_RESTARTS:
                if ((u16) (mPotModel.mFrameIndexCounter.mFramePosition >> 12) == 0) {
                    mStateCounter = mStateCounter + 1;
                    if (mStateCounter == 10) {
                        mPotModel.StartAnimation(0, 0x40000000, 0x800, 0);
                        mPotModel.mFrameIndexCounter.mFramePosition = 0x1b000;
                        mStep = POT_KOOPA_JR_POT_EXPAND_UNTIL_END;
                        StartShakeOnMatchingSlots(7, (GetCurrentSlotObject())->mContainingRectId);
                    }
                }
                break;
            case POT_KOOPA_JR_POT_EXPAND_UNTIL_END:
                if (mPotModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    mPotModel.StartAnimation(2, 0x40000000, 0x800, 0);
                    mStateCounter = 0;
                    mNodeEmitterEntry = 0;
                    mStep = POT_KOOPA_JR_POT_UNTIL_END_BREAK_POT;
                } else if ((u16) (mPotModel.mFrameIndexCounter.mFramePosition >> 12) == 0x23) {
                    StartSoundId(SE_OBJ_TSUBO_EXPAND, &mPos);
                }
                break;
            case POT_KOOPA_JR_POT_UNTIL_END_BREAK_POT:
                if (mPotModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    mPotHidden = 1;
                    u16 carriedValue =
                        ((ReactiveObject *) FindNextObjectOfKind(PROCESS_KIND_TILE_CLEAR_SWITCH, NULL))
                            ->mFlagHandles;
                    Vector spawnPosition(mPos);
                    spawnPosition.z = 0x80000;
                    ((ReactiveObject *) CreateWithStartValues(PROCESS_KIND_KOOPA_NEW_THIRD, 1, &spawnPosition, NULL,
                                                                          NULL, NULL))
                        ->mFlagHandles = carriedValue << 8;
                    SetCurrentFunc(&PotKoopaJr::AdvanceAnimationBeforeSecondAngle, 0);
                    CreateSecondEmitterAt(0, mPos);
                    CreateSecondEmitterAt(1, mPos);
                    CreateSecondEmitterAt(2, mPos);
                    CreateSecondEmitterAt(3, mPos);
                    CreateSecondEmitterAt(4, mPos);
                    CreateSecondEmitterAt(5, mPos);
                    CreateSecondEmitterAt(6, mPos);
                    StartShakeOnMatchingSlots(2, (GetCurrentSlotObject())->mContainingRectId);
                    StartSeqRememberingId(BGM_FINAL_KUPPA);
                    StartSoundId(SE_OBJ_TSUBO_BREAK, &mPos);
                    ((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mAdvanceRequested = 1;
                } else if ((u16) (mPotModel.mFrameIndexCounter.mFramePosition >> 12) == 14) {
                    ClearShakesWrapper();
                }
                break;
        }
        mPotModel.mFrameIndexCounter.AdvanceFrame();
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
        mNodeEmitterFrames = mNodeEmitterFrames + 1;
        if (mNodeEmitterFrames < 0xf0) {
            mNodeEmitterEntry =
                KeepOrCreateSecondEmitterEntry(mNodeEmitterEntry, 16, mNodePosition, NULL, NULL, NULL, NULL);
        } else {
            mNodeEmitterEntry =
                KeepOrCreateSecondEmitterEntry(mNodeEmitterEntry, 15, mNodePosition, NULL, NULL, NULL, NULL);
        }
    }
    return TRUE;
}

BOOL PotKoopaJr::AdvanceAnimationBeforeSecondAngle(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mKoopaJrModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mKoopaJrModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&PotKoopaJr::AdvanceRotateToSecondAngle, 0);
        }
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL PotKoopaJr::AdvanceRotateToSecondAngle(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mKoopaJrModel.StartAnimation(3, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mKoopaJrRotation.mAngleY = mKoopaJrRotation.mAngleY + gRotateYawPerCallByFacing[1];
        if (mKoopaJrRotation.mAngleY == -ANGLE_QUARTER_TURN) {
            SetCurrentFunc(&PotKoopaJr::AdvanceUntilSignaled, 0);
        }
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const u8 gTiltCounts[4] = {0xb, 7, 0xb, 0};

BOOL PotKoopaJr::AdvanceUntilSignaled(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mKoopaJrModel.StartAnimation(4, 0x40000000, 0x800, 0);
        StartSoundId(SE_EMY_KPJR_LAUGH, &mPos);
        s32 zoneRect[4];  // PORT: was 3, but the function writes 4 numbers
        FindZoneRectById(0, zoneRect);
        s32 rightEdge = zoneRect[0] + zoneRect[2];
        gTileMapView->StoreScrollLimit((zoneRect[0] << 4) >> 16, 1);
        gTileMapView->StoreScrollLimit((rightEdge << 4) >> 16, 0);
        ResetFollowXAndHoldTimer();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
        if ((u16) (mKoopaJrModel.mFrameIndexCounter.mFramePosition >> 12) == 9) {
            mVisibilityFrame = 0x1000;
            mKoopaJrNsbva.mAnimationObject->mFrame = mVisibilityFrame;
        }
        if (mSignaled != 0) {
            SetCurrentFunc(&PotKoopaJr::AdvanceCreateKoopaJr, 0);
        }
    }
    return TRUE;
}

const s32 gBoneFrameCounts[8] = {0x3c, 0x32, 0x28, 0x34, 0x26, 0x2d, 0x2a, 0x30};

BOOL PotKoopaJr::AdvanceCreateKoopaJr(s32 funcArgument) {
    s16 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mKoopaJrModel.mFrameIndexCounter.AdvanceFrame();
        if ((u16) (mKoopaJrModel.mFrameIndexCounter.mFramePosition >> 12) == 0x24) {
            ((PeachAndSign *) FindNextObjectOfKind(PROCESS_KIND_PEACH_AND_SIGN, NULL))->mAdvanceRequested = 1;
            u16 carriedValue =
                ((ReactiveObject *) FindNextObjectOfKind(PROCESS_KIND_TILE_CLEAR_SWITCH, NULL))
                    ->mFlagHandles;
            Vector spawnPosition(mKoopaJrPos);
            spawnPosition.z = 0x80000;
            ((ReactiveObject *) CreateKoopaJrObject(spawnPosition))->mFlagHandles = carriedValue;
            RequestEnd();
            gCourseSceneFlags = gCourseSceneFlags & ~COURSE_SCENE_FLAG_COUNTER_OFFSET;
        }
    }
    return TRUE;
}

BOOL PotKoopaJr::AdvanceCurrentFunc(s32 funcArgument) {
    return (this->*mCurrentFunc)(funcArgument);
}

BOOL PotKoopaJr::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    UpdateSlotPositionsAndZoom(mPos, 1, mContainingRectId);
    return TRUE;
}

s32 PotKoopaJr::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xe0, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0x100000;
    mKoopaJrPos.x = mPos.x;
    mKoopaJrPos.y = mPos.y;
    mKoopaJrPos.z = mPos.z;
    mKoopaJrPos.z = 0xc0000;
    mKoopaJrPos.x = mKoopaJrPos.x - 0x50000;
    mKoopaJrRotation.mAngleY = gFacingAngleY[1];
    mKoopaJrScale.x = 0x1000;
    mKoopaJrScale.y = 0x1000;
    mKoopaJrScale.z = 0x1000;
    mVisibilityFrame = 0;
    mKoopaJrNsbva.mAnimationObject->mFrame = mVisibilityFrame;
    mMainTileContact.SetBoundsFromObject(this, &gTopBounds, NULL, NULL, NULL);
    for (s32 i = 0; i < 7; i++) {
        mBonePositions[i].x = mKoopaJrPos.x;
        mBonePositions[i].y = mKoopaJrPos.y;
        mBonePositions[i].z = mKoopaJrPos.z;
        mBonePositions[i].x = mBonePositions[i].x - gBoneStartOffset[i][0];
        mBonePositions[i].y = mBonePositions[i].y + gBoneStartOffset[i][1];
        mBonePositions[i].z = gBoneStartOffset[i][2] + 0x80000;
        mBoneRotations[i].mAngleX = gBoneStartRotation[i][0];
        mBoneRotations[i].mAngleY = gBoneStartRotation[i][1];
        mBoneRotations[i].mAngleZ = gBoneStartRotation[i][2];
    }
    mPotHidden = 0;
    mBonesShown = 1;
    mNodeEmitterEntry = 0;
    mFirstEmitterEntry = 0;
    mSecondEmitterEntry = 0;
    mIsExecuteHoldSkipped = 1;
    mPendingReactions = 1;
    SetCurrentFunc(&PotKoopaJr::AdvanceTiltBonesUntilPlayerNear, 0);
    return TRUE;
}

void PotKoopaJr::RefreshNodePosition() {
    MtxFx43 nodeMatrix;
    mPotModel.TryGetNodeMatrix(1, &nodeMatrix);
    Vec3 nodeOrigin = {0, 0, 0};
    MTX_MultVec43(&nodeOrigin, &nodeMatrix, &mNodePosition);
}

s32 PotKoopaJr::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation = mRotation;
    if (mPotHidden == 0) {
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
        mPotModel.mDrawMatrix = gScratchMatrix;
        mPotModel.DrawWithScale(&mScale);
        RefreshNodePosition();
    }
    drawPos.x = mKoopaJrPos.x;
    drawPos.y = mKoopaJrPos.y;
    drawPos.z = mKoopaJrPos.z;
    drawRotation.mAngleX = mKoopaJrRotation.mAngleX;
    drawRotation.mAngleY = mKoopaJrRotation.mAngleY;
    drawRotation.mAngleZ = mKoopaJrRotation.mAngleZ;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mKoopaJrModel.mDrawMatrix = gScratchMatrix;
    mKoopaJrModel.DrawWithScale(&mKoopaJrScale);
    if (mBonesShown == 1) {
        Vector boneScale;
        boneScale.x = 0x1000;
        boneScale.y = 0x1000;
        boneScale.z = 0x1000;
        for (s32 i = 0; i < 7; i++) {
            drawRotation.mAngleX = mBoneRotations[i].mAngleX;
            drawRotation.mAngleY = mBoneRotations[i].mAngleY;
            drawRotation.mAngleZ = mBoneRotations[i].mAngleZ;
            drawPos.x = mBonePositions[i].x;
            drawPos.y = mBonePositions[i].y;
            drawPos.z = mBonePositions[i].z;
            CallWrapPositionFunc(&drawPos, &drawRotation, 1);
            WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
            ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
            mBoneModels[gBoneModelIndex[i]].mDrawMatrix = gScratchMatrix;
            mBoneModels[gBoneModelIndex[i]].DrawWithScale(&boneScale);
        }
    }
    return TRUE;
}

ParabolaSet::ParabolaSet() {}

ParabolaSet::~ParabolaSet() {}

void ParabolaSet::ResetParabola(Vector *targetPtr, Vector *startPtr, s32 index, s32 peakHeight, s32 frameCount) {
    Vector difference = ComputeVectorDifference(*targetPtr, *startPtr);
    mElapsedFrames[index] = 0;
    mTarget.x = targetPtr->x;
    mTarget.y = targetPtr->y;
    mTarget.z = targetPtr->z;
    mLastHeight[index] = 0;
    mFrameCounts[index] = frameCount;
    mHeightFactor[index] = FX_Div(peakHeight << 3, (mFrameCounts[index] * mFrameCounts[index]) << 12) >> 1;
    s32 frameCountFixedPoint = mFrameCounts[index] << 12;
    s32 verticalSpeed = FX_Div(difference.y, frameCountFixedPoint);
    if (verticalSpeed < 0) {
        verticalSpeed = -verticalSpeed;
    }
    mVerticalSpeedPerCall[index] = verticalSpeed;
    s32 horizontalSpeed = FX_Div(difference.x, frameCountFixedPoint);
    if (horizontalSpeed < 0) {
        horizontalSpeed = -horizontalSpeed;
    }
    mHorizontalSpeedPerCall[index] = horizontalSpeed;
}

BOOL ParabolaSet::AdvanceParabola(Vector *position, s32 index) {
    if (mElapsedFrames[index] < mFrameCounts[index]) {
        mElapsedFrames[index] = mElapsedFrames[index] + 1;
        s32 elapsedFrames = mElapsedFrames[index];
        s32 heightOffset =
            MUL_FIXED12_ROUNDED(mHeightFactor[index], (elapsedFrames * (mFrameCounts[index] - elapsedFrames)) << 12);
        ApproachTargetValue2(&position->x, mTarget.x, mHorizontalSpeedPerCall[index]);
        position->y = position->y - mLastHeight[index];
        ApproachTargetValue2(&position->y, mTarget.y, mVerticalSpeedPerCall[index]);
        position->y = position->y + heightOffset;
        mLastHeight[index] = heightOffset;
        return FALSE;
    }
    return TRUE;
}
