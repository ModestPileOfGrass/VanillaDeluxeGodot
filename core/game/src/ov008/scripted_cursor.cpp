#include "ov008/world_map.h"
#include "main/save_blocks.h"
#include "ov008/common.h"
#include "ov008/world_map_scene.h"
#include "ov008/scripted_cursor.h"
#include "ov008/world_select_camera.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/sound_requests.h"
#include "main/slot_players.h"
#include "main/emitter_managers.h"
#include "ov008/world_select_ring.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed12.h"
#include "matrix_4x3_basic_2.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"

template <class T> struct KindPaletteOffsets {
    static const u16 sOffsets[2];
};
template <class T> const u16 KindPaletteOffsets<T>::sOffsets[2] = {0, 0xffff};

ProcessKindRecord gScriptedCursorRecord = {{CreateScriptedCursor, 0x140, 0x127}, AcquireScriptedCursorFiles};
CursorFilePair gCursorFilePairs[2] = {{0x61c, 0x61b}, {0x61e, 0x61d}};

void (ScriptedCursor::*gScriptedCursorEnterFuncs[])() = {
    &ScriptedCursor::NopStateHandler, &ScriptedCursor::EnterFollowPath, &ScriptedCursor::EnterHideTimer,
    &ScriptedCursor::EnterEndTimer};

void (ScriptedCursor::*gScriptedCursorStateFuncs[])() = {
    &ScriptedCursor::AdvanceStartOnHandlersEnabled, &ScriptedCursor::AdvanceFollowPath,
    &ScriptedCursor::AdvanceHideTimer, &ScriptedCursor::AdvanceEndTimer};

void RoamingModel::DrawModelsWithTexPlttBase(MtxFx43 *drawMatrix, Vector *scale, Vector *roamingOffset) {
    if (KindPaletteOffsets<int>::sOffsets[mKind] != 0xffff) {
        NNSG3dResMatData *material = mBodyNsbmdAndNsbca.GetMatData(0);
        u16 texturePaletteOffsetByKind = KindPaletteOffsets<int>::sOffsets[mKind];
        material->mTexPlttBase = texturePaletteOffsetByKind + gTexPlttBase;
    }
    mBodyNsbmdAndNsbca.mDrawMatrix = *drawMatrix;
    mBodyNsbmdAndNsbca.DrawWithScale(scale);
    if (mKind == 0) {
        MtxFx43 nodeMatrix;
        if (mBodyNsbmdAndNsbca.TryGetNodeMatrix(3, &nodeMatrix) == 0) {
            return;
        }
        gScratchMatrix = nodeMatrix;
        ConcatRotationMatrixX(&gScratchMatrix, -0x4000);
        ConcatRotationMatrixY(&gScratchMatrix, -0x8000);
        ConcatTranslationMatrix(&gScratchMatrix, 0, 0x5000, 0);
        mSecondNsbmd.mDrawMatrix = gScratchMatrix;
        mSecondNsbmd.DrawWithScale(scale);
    } else if (mKind == 1) {
        MtxFx43 translation;
        MtxFx43 combinedMatrix;
        WriteTranslationMatrix(&translation, 0, -roamingOffset->y, 0);
        MTX_Concat43(&translation, drawMatrix, &combinedMatrix);
        mSecondNsbmd.mDrawMatrix = combinedMatrix;
        mSecondNsbmd.DrawWithScale(scale);
    }
}

void RoamingModel::AdvanceAnimations() {
    mBodyNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    if (mKind != 1) {
        return;
    }
    mSecondNsbca.AdvanceAnimationFrame();
}

void RoamingModel::StartAnimations(s32 animationIndex) {
    mBodyNsbmdAndNsbca.StartAnimation(gBodyAnimationIndices[mKind][animationIndex], 0, 0x800, 0);
    if (mKind != 1) {
        return;
    }
    mSecondNsbca.StartAnimation(gSecondAnimationIndices[animationIndex], 0, 0x800, 0);
}

BOOL LoadFilesAndTexPlttBase(void) {
    LoadedFile *modelFile = AcquireHeapFileInActiveSlots(FILE_ENEMY_HAMMER_BROS_NSBMD, 0);
    if (modelFile != NULL) {
        NNSG3dResMdlSet *modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFile);
        NNSG3dResDictEntryHeader *modelDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
        NNSG3dResMdl *model = PTR_AT(NNSG3dResMdl, modelSet, modelDictEntry->mUnk_04);
        NNSG3dResMat *materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
        NNSG3dResDictEntryHeader *materialDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        NNSG3dResMatData *materialEntry = PTR_AT(NNSG3dResMatData, materialBlock, materialDictEntry->mUnk_04);
        gTexPlttBase = materialEntry->mTexPlttBase;
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HAMMER_BROS_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_HAMMER_MAP_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBTP, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_SWING_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_SHADOW_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_SHADOW_NSBCA, 0);
    return TRUE;
}

Process *CreateScriptedCursor(void) {
    return new ScriptedCursor();
}

s32 ScriptedCursor::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return 0;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mIsModelShown = 1;
    mCursorModel.StartAnimation(0, 0, 0x1000, 0);
    CursorScriptView creationParams;
    creationParams.mWord = mCreationParam;
    mScriptIndex = creationParams.mFields.mUnk_00;
    mScriptPairPtr = gCurrentScriptPairs[mScriptIndex];
    mIsAnimationReversed = 0;
    s32 playbackSpeed = 0x1000;
    if ((mScriptPairPtr[1] & 0x10) != 0) {
        mIsAnimationReversed = 1;
        playbackSpeed = -playbackSpeed;
    }
    mPlayerCursorNsbmdAndMoveNsbca.StartAnimation(gCurrentPaths[mScriptPairPtr[0]].mAnimationIndex, 0x40000000,
                                                  playbackSpeed, 0);
    mPlayerCursorNsbmdAndMoveNsbca.mRenderObject.mFlag = mPlayerCursorNsbmdAndMoveNsbca.mRenderObject.mFlag | 4;
    if (mIsAnimationReversed != 0) {
        mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.mFramePosition =
            mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
    }
    if ((mScriptPairPtr[1] & 8) != 0) {
        s32 initialScale = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 6;
        initialScale = 0x1000 - initialScale;
        if (initialScale < 0) {
            initialScale = 0;
        }
        mScale.x = initialScale;
        mScale.y = initialScale;
        mScale.z = initialScale;
    }
    SetState(SCRIPTED_CURSOR_STATE_FOLLOW_PATH);
    return 1;
}

BOOL ScriptedCursor::TryCreateModelsOrLocateTexture() {
    CursorFilePairView creationParams;
    creationParams.mWord = mCreationParam;
    s32 worldIndex = gSaveCache.mWorldIndex;
    mFilePairIndex = creationParams.mFields.mUnk_1c & 1;
    NNSG3dResFileHeader *cursorModelFile = FindSlotFileData(gCursorFilePairs[mFilePairIndex].mModelFileId);
    NNSG3dResFileHeader *cursorAnimationFile = FindSlotFileData(gCursorFilePairs[mFilePairIndex].mAnimationFileId);
    if (mCursorModel.TryInitModelAndAnm(cursorModelFile, cursorAnimationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *playerCursorModelFile = FindSlotFileData(FILE_MAP_PLAYER_CURSOR_NSBMD);
    NNSG3dResFileHeader *playerCursorMoveFile = FindSlotFileData(GetWorldFileId(worldIndex, 1));
    if (mPlayerCursorNsbmdAndMoveNsbca.TryInitModelAndAnm(playerCursorModelFile, playerCursorMoveFile, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 ScriptedCursor::Release() {
    gWorldMapFlags = gWorldMapFlags | 4;
    return 1;
}

void ScriptedCursor::NotifyEndRequested() {}

s32 ScriptedCursor::DrawObject() {
    if ((gWorldMapFlags & 1) != 0) {
        if (mIsModelShown != 0) {
            Vector unitScale(0x1000, 0x1000, 0x1000);
            WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
            mPlayerCursorNsbmdAndMoveNsbca.DrawWithMatrixAndScale(&gScratchMatrix, &unitScale);
            mPlayerCursorNsbmdAndMoveNsbca.TryGetNodeMatrix(0, &gScratchMatrix);
            mNodePos.x = gScratchMatrix.mRows[3].x;
            mNodePos.y = gScratchMatrix.mRows[3].y;
            mNodePos.z = gScratchMatrix.mRows[3].z;
            if ((gWorldMapFlags & 1) != 0) {
                if (mIsAnimationReversed != 0) {
                    ConcatRotationMatrixY(&gScratchMatrix, -0x8000);
                }
                MtxFx43 cursorMatrix = gScratchMatrix;
                if (mState == SCRIPTED_CURSOR_STATE_HIDE_TIMER) {
                    cursorMatrix.mRows[0].x = 0x1000;
                    cursorMatrix.mRows[0].y = 0;
                    cursorMatrix.mRows[0].z = 0;
                    cursorMatrix.mRows[1].x = 0;
                    cursorMatrix.mRows[1].y = 0x1000;
                    cursorMatrix.mRows[1].z = 0;
                    cursorMatrix.mRows[2].x = 0;
                    cursorMatrix.mRows[2].y = 0;
                    cursorMatrix.mRows[2].z = 0x1000;
                }
                mCursorModel.DrawWithMatrixAndScale(&cursorMatrix, &mScale);
            }
        } else {
            Vector cameraTarget(gCameraTargetPos.x, gCameraTargetPos.y, gCameraTargetPos.z);
            mRemainingDistance = ApproachTargetValueByFraction(&mNodePos.x, cameraTarget.x, 0x200, 0x10000, 0x4400);
        }
        gCameraTargetPos.x = mNodePos.x;
        gCameraTargetPos.y = 0;
        gCameraTargetPos.z = 0;
    }
    return 1;
}

s32 ScriptedCursor::AdvanceOnExecute() {
    if (gIsMapPaused != 0) {
        return 1;
    }
    if ((gWorldMapFlags & 1) != 0) {
        AdvanceState();
    }
    return 1;
}

void ScriptedCursor::NopStateHandler() {}

void ScriptedCursor::AdvanceStartOnHandlersEnabled() {
    if (gIsMapHandlersEnabled == 0) {
        return;
    }
    SetState(SCRIPTED_CURSOR_STATE_FOLLOW_PATH);
}

void ScriptedCursor::EnterFollowPath() {
    mOnGroundObjectId = 0;
    mPrevHeight = mNodePos.y;
    mIsInAir = 0;
    u8 pairFlags = mScriptPairPtr[1];
    if ((pairFlags & 4) != 0) {
        gBuildingIndex = pairFlags & 3;
    }
}

void ScriptedCursor::AdvanceFollowPath() {
    u8 pairFlags = mScriptPairPtr[1];
    if ((pairFlags & 4) != 0) {
        if (mScale.x != 0) {
            mScale.x = mScale.x - 0x40;
            mScale.y = mScale.y - 0x40;
            mScale.z = mScale.z - 0x40;
        }
    } else if ((pairFlags & 8) != 0) {
        if (mScale.x < 0x1000) {
            mScale.x = mScale.x + 0x40;
            mScale.y = mScale.y + 0x40;
            mScale.z = mScale.z + 0x40;
        }
    } else {
        s32 nodeHeight = mNodePos.y;
        s32 heightDelta = mPrevHeight;
        mPrevHeight = nodeHeight;
        u8 wasInAir = mIsInAir;
        heightDelta = nodeHeight - heightDelta;
        if (wasInAir != 0) {
            if (heightDelta < 0) {
                heightDelta = -heightDelta;
            }
            if (heightDelta < 16) {
                CreateEmitterAt(13, &mNodePos);
                mIsInAir = 0;
            }
        } else {
            if (heightDelta > 16) {
                CreateEmitterAt(13, &mNodePos);
                mIsInAir = 1;
            } else {
                mOnGroundObjectId = KeepOrAddEmitterEntry(mOnGroundObjectId, 21, mNodePos, NULL, NULL, NULL, NULL);
            }
            if (mFilePairIndex == 0) {
                if (mCursorModel.mFrameIndexCounter.DoesStepPassFrame(3) != 0 ||
                    mCursorModel.mFrameIndexCounter.DoesStepPassFrame(18) != 0) {
                    StartSoundId(SE_EMY_MAP_KPJR_FOOT, NULL);
                }
            }
        }
    }
    mCursorModel.mFrameIndexCounter.AdvanceFrame();
    mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.AdvanceFrame();
    if (mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    u8 previousPairFlags = mScriptPairPtr[1];
    if ((previousPairFlags & 4) != 0) {
        gBuildingIndex = previousPairFlags & 3;
        gWorldMapFlags = gWorldMapFlags | 0x10;
    } else if ((previousPairFlags & 8) != 0) {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    }
    mScriptPairPtr = mScriptPairPtr + 2;
    if ((mScriptPairPtr[1] & 4) != 0 && mFilePairIndex != 0) {
        StartSoundId(SE_EMY_MAP_KPJR_JUMP, NULL);
    }
    if ((mScriptPairPtr[1] & 0x20) != 0 && mFilePairIndex != 0) {
        StartSoundId(SE_VOC_MAP_P_HELP, NULL);
    }
    if (mScriptPairPtr[0] == 0xff) {
        if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0) {
            this->RequestEnd();
            return;
        }
        SetState(SCRIPTED_CURSOR_STATE_HIDE_TIMER);
        return;
    }
    mIsAnimationReversed = 0;
    s32 playbackSpeed = 0x1000;
    if ((mScriptPairPtr[1] & 0x10) != 0) {
        mIsAnimationReversed = 1;
        playbackSpeed = -playbackSpeed;
    }
    mPlayerCursorNsbmdAndMoveNsbca.StartAnimation(gCurrentPaths[mScriptPairPtr[0]].mAnimationIndex, 0x40000000,
                                                  playbackSpeed, 0);
    if (mIsAnimationReversed != 0) {
        mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.mFramePosition =
            mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
    }
}

void ScriptedCursor::EnterHideTimer() {
    mTimer = FRAMES_PER_SECOND;
}

void ScriptedCursor::AdvanceHideTimer() {
    mCursorModel.mFrameIndexCounter.AdvanceFrame();
    mTimer = mTimer - 1;
    if (mTimer != 0) {
        return;
    }
    mIsModelShown = 0;
    if ((gWorldMapFlags & 8) != 0) {
        gCameraHorizontal = gCameraTargetPos.x;
        gIsTargetFromCameraHorizontal = 1;
        this->RequestEnd();
    } else {
        SetState(SCRIPTED_CURSOR_STATE_END_TIMER);
    }
}

void ScriptedCursor::EnterEndTimer() {
    if (mScriptIndex == 0) {
        gIsCharacterModelDrawn = 1;
    }
    mRemainingDistance = 1;
    mTimer = 10;
}

void ScriptedCursor::AdvanceEndTimer() {
    if (mRemainingDistance != 0) {
        return;
    }
    mTimer = mTimer - 1;
    if (mTimer != 0) {
        return;
    }
    gCameraHorizontal = gCameraTargetPos.x;
    this->RequestEnd();
}

void ScriptedCursor::SetState(s32 newState) {
    mState = newState;
    mStateFunc = gScriptedCursorStateFuncs[newState];
    mEnterPending = 1;
}

void ScriptedCursor::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gScriptedCursorEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

BOOL AcquireScriptedCursorFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_MAP_CURSOR_KOOPA_JR_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_CURSOR_KOOPA_JR_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_CURSOR_PEACH_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_CURSOR_PEACH_NSBCA, 0);
    return TRUE;
}
