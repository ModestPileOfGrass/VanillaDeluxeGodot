#include "ov130/sound_engine.h"
#include "ov127/common.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "main/save_blocks.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "main/g3x_init.h"
#include "main/minigames_text_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "sound_main_init_and_channel_locks.h"
#include "sound_archive_item_loading.h"
#include "stream_main_and_output_effects.h"
#include "sound_command_queue_7.h"
#include "ov130/animation_file.h"
#include "ov130/menu_widgets.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "main/remembered_game_state.h"
#include "main/slot_players.h"
#include "main/file_slot_loading.h"
#include "main/common.h"
#include "autoload_2/vector.h"
#include "geometry_buffer_op_write.h"
#include "fixed_vector_math_3.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "animation_object_calc.h"
#include "render_object_animation_objects.h"
#include "model_draw_state.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "render_object_resources.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_init_function.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "autoload_3/scratch_matrix.h"
#include "ov130/common.h"
#include "model_set_and_texture_getters.h"

const s32 gEntryCellRecordsByteSize = 360;
const Vec3 gDrawWithScaleDefaultScale = {0x1000, 0x1000, 0x1000};
const Vec3 gDrawWithScaleAddressDefaultScale = {0x1000, 0x1000, 0x1000};
static const s32 gUnreadOne = 1;

void FrameSequence::SetupFromTable(FrameSequenceTable *table, s32 listIndex, u8 cycleCount, u8 isRunning,
                                   u8 isSequenceShown) {
    mRows = table->mRows;
    mRowCount = table->mRowCount;
    TryStartFirstImage();
    mPaletteOverride = -1;
    mPriorityOverride = -1;
    mScale.mX = 0x1000;
    mScale.mY = 0x1000;
    mAngle = 0;
    mCyclesRemaining = cycleCount;
    mIsRunning = isRunning;
    mIsShown = isSequenceShown;
    mIsEntryTransformKept = 1;
    mListIndex = listIndex;
    mScreenGap = 0;
}

void FrameSequence::AdvanceImage() {
    if (mIsRunning == 0) {
        return;
    }
    mImageShownFrames += gIrqsPerFrame;
    if (mImageShownFrames < mImageFrameCount) {
        return;
    }
    mImageShownFrames = 0;
    if (TryStartImage(mImageIndex + 1) != 0) {
        return;
    }
    if (mCyclesRemaining == 0) {
        TryStartFirstImage();
        return;
    }
    if (mCyclesRemaining <= 1) {
        mIsRunning = 0;
        return;
    }
    mCyclesRemaining = mCyclesRemaining - 1;
    TryStartFirstImage();
}

void FrameSequence::DrawImage(s32 column, s32 row) {
    if (mIsShown == 0) {
        return;
    }
    if (mOamEntries == NULL) {
        return;
    }
    if (mScale.mX == 0x1000 && mScale.mY == 0x1000 && mAngle == 0) {
        if (mListIndex == 2) {
            AddOamEntriesWithScaleAndAngle(0, mOamEntries, column, row + (mScreenGap + 0xc0), mPaletteOverride,
                                           mPriorityOverride, 0x1000, 0x1000, 0, -1);
            AddOamEntriesToSecondListEx(mOamEntries, column, row, mPaletteOverride, mPriorityOverride);
        } else if (mListIndex == 1) {
            AddOamEntriesToSecondListEx(mOamEntries, column, row, mPaletteOverride, mPriorityOverride);
        } else {
            AddOamEntriesWithScaleAndAngle(0, mOamEntries, column, row, mPaletteOverride, mPriorityOverride, 0x1000,
                                           0x1000, 0, -1);
        }
        return;
    }
    if (mIsEntryTransformKept == 0) {
        mOamEntries->mUnk_00 = (mOamEntries->mUnk_00 & 0xc1fffcff) | 0x100;
    }
    if (mListIndex == 2) {
        AddOamEntriesWithScaleAndAngle(0, mOamEntries, column, row + (mScreenGap + 0xc0), mPaletteOverride,
                                       mPriorityOverride, mScale.mX, mScale.mY, mAngle, -1);
        AddOamEntriesWithScaleAndAngle(1, mOamEntries, column, row, mPaletteOverride, mPriorityOverride, mScale.mX,
                                       mScale.mY, mAngle, -1);
    } else {
        AddOamEntriesWithScaleAndAngle(mListIndex, mOamEntries, column, row, mPaletteOverride, mPriorityOverride,
                                       mScale.mX, mScale.mY, mAngle, -1);
    }
}

BOOL FrameSequence::TryStartImage(s32 imageIndex) {
    if (imageIndex >= mRowCount) {
        return FALSE;
    }
    mImageIndex = imageIndex;
    mOamEntries = mRows[imageIndex].mOamEntries;
    mImageFrameCount = mRows[imageIndex].mFrameCount;
    mImageShownFrames = 0;
    return TRUE;
}

BOOL FrameSequence::TryStartFirstImage() {
    return TryStartImage(0);
}

ModelRenderDefaultScaleRoot::ModelRenderDefaultScaleRoot() {}

ModelRenderDefaultScaleRoot::~ModelRenderDefaultScaleRoot() {}

NNSG3dResMdl *FindModelAndTextureUnguarded(NNSG3dResFileHeader *modelFile, s32 modelIndex, NNSG3dResTex **outTexture) {
    NNSG3dResMdlSet *modelSet = NNS_G3dGetMdlSet(modelFile);
    NNSG3dResDictEntryHeader *entryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    NNSG3dResMdl *model =
        PTR_AT(NNSG3dResMdl, modelSet, *(u32 *) (entryHeader->mData + entryHeader->mSizeUnit * modelIndex));
    *outTexture = NNS_G3dGetTex(modelFile);
    return model;
}

ModelRenderDefaultScale::ModelRenderDefaultScale() {
    mModelResource = NULL;
    mTexture = NULL;
}

ModelRenderDefaultScale::~ModelRenderDefaultScale() {}

BOOL ModelRenderDefaultScale::InitRenderObject(NNSG3dResFileHeader *modelFile, u32 modelIndex, s32 polygonId) {
    mModelResource = FindModelAndTextureUnguarded(modelFile, modelIndex, &mTexture);
    if (mModelResource == NULL) {
        return FALSE;
    }
    NNS_G3dRenderObjInit(&mRenderObject, mModelResource);
    NNS_G3dMdlSetMdlPolygonIDAll(mModelResource, polygonId);
    return TRUE;
}

void ModelRenderDefaultScale::NopBeforeMatrixRefresh() {}

void ModelRenderDefaultScale::DrawRenderObject() {
    NNS_G3dDraw(&mRenderObject);
}

void ModelRenderDefaultScale::FlushGlobalState() {
    NNS_G3dGlbFlushP();
}

void ModelRenderDefaultScale::DrawWithScale(const Vec3 *scale) {
    MI_Copy36B(&mDrawMatrix, &NNS_G3dGlb.mPrmBaseRot);
    NNS_G3dGlb.mFlag &= ~0xa4;
    NNS_G3dGlbSetBaseTrans(&mDrawMatrix.mRows[3]);
    if (scale != NULL) {
        NNS_G3dGlbSetBaseScale(scale);
    } else {
        NNS_G3dGlbSetBaseScale(&gDrawWithScaleDefaultScale);
    }
    FlushGlobalState();
    DrawRenderObject();
}

void ModelRenderDefaultScale::DrawWithoutTransformSetup() {
    DrawRenderObject();
}

void ModelRenderDefaultScale::DrawWithScaleAddress(const Vec3 *scale) {
    MI_Copy36B(&mDrawMatrix, &NNS_G3dGlb.mPrmBaseRot);
    NNS_G3dGlb.mFlag &= ~0xa4;
    NNS_G3dGlbSetBaseTrans(&mDrawMatrix.mRows[3]);
    if (scale != NULL) {
        NNS_G3dGlbSetBaseScale(scale);
    } else {
        NNS_G3dGlbSetBaseScale(&gDrawWithScaleAddressDefaultScale);
    }
    FlushGlobalState();
    DrawRenderObject();
}

void ModelRenderDefaultScale::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback, u8 *callbackData,
                                                      u8 commandId, u32 callTiming) {
    NNS_G3dRenderObjSetCallBack(&mRenderObject, renderCallback, callbackData, commandId, callTiming);
}

void ModelRenderDefaultScale::SetInitFunc(NNSG3dSbcCallBackFunc initFunc) {
    NNS_G3dRenderObjSetInitFunc(&mRenderObject, initFunc);
}

NNSG3dResMatData *ModelRenderDefaultScale::GetMatData(s32 matIndex) {
    NNSG3dResMat *materialSet = PTR_AT(NNSG3dResMat, mModelResource, mModelResource->mOfsMat);
    NNSG3dResDictEntryHeader *entryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
    return PTR_AT(NNSG3dResMatData, materialSet, *(u32 *) (entryHeader->mData + entryHeader->mSizeUnit * matIndex));
}

ModelRenderDefaultScaleAnimation::ModelRenderDefaultScaleAnimation() {
    mAnimationResource = NULL;
    mAnimationObject = NULL;
    mAnimationIndex = 0;
    mFrameIndexCounter.mFramePosition = 0;
    mFrameIndexCounter.mSpeedPerCall = 0x1000;
}

ModelRenderDefaultScaleAnimation::~ModelRenderDefaultScaleAnimation() {
    if (mAnimationObject != NULL) {
        ForwardFreeToCurrentHeap(mAnimationObject);
        mAnimationObject = NULL;
    }
}

BOOL ModelRenderDefaultScaleAnimation::TryInitModelAndAnm(NNSG3dResFileHeader *modelFile,
                                                          NNSG3dResFileHeader *animationFile, u32 modelIndex,
                                                          s32 animationIndex, s32 polygonId) {
    if (InitRenderObject(modelFile, modelIndex, polygonId) == 0) {
        return FALSE;
    }
    mAnimationFile = animationFile;
    if (mAnimationFile == NULL) {
        return FALSE;
    }
    AnimationResource *animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    if (animationResource == NULL) {
        return FALSE;
    }
    u32 animationObjectSize = NNS_G3dAnmObjCalcSizeRequired(animationResource, mModelResource);
    mAnimationResource = animationResource;
    mAnimationObject = (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(animationObjectSize);
    if (mAnimationObject == NULL) {
        return FALSE;
    }
    mAnimationIndex = animationIndex;
    NNS_G3dAnmObjInit(mAnimationObject, mAnimationResource, mModelResource, NULL);
    mFrameIndexCounter.ResetFrameCounter(mAnimationResource->mFrameCount, 0, 0x1000, 0);
    NNS_G3dRenderObjAddAnmObj(&mRenderObject, mAnimationObject);
    return TRUE;
}

void ModelRenderDefaultScaleAnimation::DrawWithScale(const Vec3 *scale) {
    mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    ModelRenderDefaultScale::DrawWithScale(scale);
}

void ModelRenderDefaultScaleAnimation::DrawWithoutTransformSetup() {
    mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    ModelRenderDefaultScale::DrawWithoutTransformSetup();
}

void ModelRenderDefaultScaleAnimation::DrawWithScaleAddress(const Vec3 *scale) {
    mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    ModelRenderDefaultScale::DrawWithScaleAddress(scale);
}

void ModelRenderDefaultScaleAnimation::StartAnm(NNSG3dResFileHeader *animationFile, s32 animationIndex,
                                                u32 counterFlags, s32 animationSpeed, u16 startFrame) {
    AnimationResource *animationResource = (AnimationResource *) GetFileEntryByIndex(animationFile, animationIndex);
    if (mAnimationResource == animationResource) {
        mFrameIndexCounter.ReplaceClampBits(counterFlags);
        mFrameIndexCounter.mSpeedPerCall = animationSpeed;
        return;
    }
    mAnimationResource = animationResource;
    mAnimationFile = animationFile;
    mAnimationIndex = animationIndex;
    NNS_G3dRenderObjRemoveAnmObj(&mRenderObject, mAnimationObject);
    NNS_G3dAnmObjInit(mAnimationObject, animationResource, mModelResource, 0);
    mFrameIndexCounter.ResetFrameCounter(animationResource->mFrameCount, counterFlags, animationSpeed, startFrame);
    NNS_G3dRenderObjAddAnmObj(&mRenderObject, mAnimationObject);
}

ModelRenderDefaultScaleBlend::ModelRenderDefaultScaleBlend() {
    s32 i;
    for (i = 0; i < 2; i++) {
        mAnimationEntries[i].mAnimationObject = NULL;
        mAnimationEntries[i].mAdded = 0;
    }
    mPreviousAnimationResource = NULL;
    mAnimationIndex = 0;
    mPreviousAnimationIndex = 0;
    mCurrentEntryIndex = 0;
    mPreviousEntryIndex = 0;
    mFrameIndexCounter.mFramePosition = 0;
    mFrameIndexCounter.mSpeedPerCall = 0x1000;
    mBlendRatio = 0x1000;
}

ModelRenderDefaultScaleBlend::~ModelRenderDefaultScaleBlend() {
    s32 i;
    for (i = 0; i < 2; i++) {
        if (mAnimationEntries[i].mAnimationObject != NULL) {
            ForwardFreeToCurrentHeap(mAnimationEntries[i].mAnimationObject);
            mAnimationEntries[i].mAnimationObject = NULL;
        }
    }
}

BOOL ModelRenderDefaultScaleBlend::TryInitModelAndAnmEntries(NNSG3dResFileHeader *modelFile,
                                                             NNSG3dResFileHeader *animationFile, u32 modelIndex,
                                                             s32 animationIndex, s32 polygonId) {
    s32 i;
    AnimationResource *animationResource;
    u32 animationObjectSize;
    if (InitRenderObject(modelFile, modelIndex, polygonId) == 0) {
        return FALSE;
    }
    mAnimationFile = animationFile;
    animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    if (animationResource == NULL) {
        return FALSE;
    }
    animationObjectSize = NNS_G3dAnmObjCalcSizeRequired(animationResource, mModelResource);
    for (i = 0; i < 2; i++) {
        mAnimationEntries[i].mAnimationObject = (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(animationObjectSize);
        if (mAnimationEntries[i].mAnimationObject == NULL) {
            return FALSE;
        }
        NNS_G3dAnmObjInit(mAnimationEntries[i].mAnimationObject, animationResource, mModelResource, NULL);
    }
    mAnimationResource = animationResource;
    mAnimationIndex = animationIndex;
    mFrameIndexCounter.ResetFrameCounter(animationResource->mFrameCount, 0, 0x1000, 0);
    AddAnimationObjectEntry(&mAnimationEntries[mCurrentEntryIndex]);
    return TRUE;
}

void ModelRenderDefaultScaleBlend::AddAnimationObjectEntry(AnimationObjectEntry *entry) {
    NNS_G3dRenderObjAddAnmObj(&mRenderObject, entry->mAnimationObject);
    entry->mAdded = 1;
}

void ModelRenderDefaultScaleBlend::RemoveAnimationObjectEntry(AnimationObjectEntry *entry) {
    if (entry->mAdded == 0) {
        return;
    }
    NNS_G3dRenderObjRemoveAnmObj(&mRenderObject, entry->mAnimationObject);
    entry->mAdded = 0;
}

void ModelRenderDefaultScaleBlend::DrawWithScale(const Vec3 *scale) {
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mRatio = mBlendRatio;
    mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio = 0x1000 - mBlendRatio;
    ModelRenderDefaultScale::DrawWithScale(scale);
}

void ModelRenderDefaultScaleBlend::DrawWithoutTransformSetup() {
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mRatio = mBlendRatio;
    mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio = 0x1000 - mBlendRatio;
    ModelRenderDefaultScale::DrawWithoutTransformSetup();
}

void ModelRenderDefaultScaleBlend::DrawWithScaleAddress(const Vec3 *scale) {
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mRatio = mBlendRatio;
    mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio = 0x1000 - mBlendRatio;
    ModelRenderDefaultScale::DrawWithScaleAddress(scale);
}

void ModelRenderDefaultScaleBlend::AdvanceAnimationBlend() {
    mFrameIndexCounter.AdvanceFrame();
    if (mBlendRatio >= 0x1000) {
        return;
    }
    mBlendRatio += mBlendRatioPerCall;
    if (mBlendRatio < 0x1000) {
        return;
    }
    mBlendRatio = 0x1000;
    RemoveAnimationObjectEntry(&mAnimationEntries[mPreviousEntryIndex]);
}

void ModelRenderDefaultScaleBlend::StartAnimationBlend(NNSG3dResFileHeader *animationFile, s32 animationIndex,
                                                       s32 blendLength, s32 counterFlags, s32 animationSpeed,
                                                       u16 startFrame) {
    AnimationResource *animationResource = (AnimationResource *) GetFileEntryByIndex(animationFile, animationIndex);
    if (mAnimationResource == animationResource) {
        mFrameIndexCounter.ReplaceClampBits(counterFlags);
        mFrameIndexCounter.mSpeedPerCall = animationSpeed;
        return;
    }
    if (mPreviousAnimationIndex == animationIndex && mBlendRatio != 0x1000) {
        mBlendRatio = mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio;
    } else {
        mBlendRatio = 0;
    }
    mPreviousAnimationResource = mAnimationResource;
    mAnimationResource = animationResource;
    mPreviousAnimationIndex = mAnimationIndex;
    mAnimationIndex = animationIndex;
    mPreviousEntryIndex = mCurrentEntryIndex;
    mCurrentEntryIndex = (mCurrentEntryIndex + 1) & 1;
    RemoveAnimationObjectEntry(&mAnimationEntries[mCurrentEntryIndex]);
    NNS_G3dAnmObjInit(mAnimationEntries[mCurrentEntryIndex].mAnimationObject, animationResource, mModelResource, NULL);
    AddAnimationObjectEntry(&mAnimationEntries[mCurrentEntryIndex]);
    mFrameIndexCounter.ResetFrameCounter(mAnimationResource->mFrameCount, counterFlags, animationSpeed, startFrame);
    if (blendLength <= 0) {
        mBlendRatio = 0x1000;
        RemoveAnimationObjectEntry(&mAnimationEntries[mPreviousEntryIndex]);
        return;
    }
    mBlendRatioPerCall = FX_Div(0x1000, (blendLength + 1) << 12);
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mRatio = mBlendRatio;
    mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio = 0x1000 - mBlendRatio;
}

MaterialShapeModel::MaterialShapeModel() {}

MaterialShapeModel::~MaterialShapeModel() {}

void MaterialShapeModel::LocateModelAndTex(NNSG3dResFileHeader *modelFile, s32 modelIndex,
                                           NNSG3dResFileHeader *textureFile) {
    NNSG3dResMdlSet *modelSet = NNS_G3dGetMdlSet(modelFile);
    NNSG3dResDictEntryHeader *entryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    mModelResource =
        PTR_AT(NNSG3dResMdl, modelSet, *(u32 *) (entryHeader->mData + entryHeader->mSizeUnit * modelIndex));
    if (textureFile != NULL) {
        mTexture = NNS_G3dGetTex(textureFile);
    }
}

void MaterialShapeModel::DrawMaterialShape(void *matrix, s32 sendMat, void *threeWords, s32 materialIndex,
                                           s32 shapeIndex) {
    NNS_G3dGeBufferOP_N(0x17, &NNS_G3dGlb.mCameraMtx, 12);
    NNS_G3dGeBufferOP_N(0x19, matrix, 12);
    if (threeWords != NULL) {
        NNS_G3dGeBufferOP_N(0x1b, threeWords, 3);
    }
    NNS_G3dDraw1Mat1Shp(mModelResource, materialIndex, shapeIndex, sendMat);
}

void MaterialShapeModel::DrawTwiceWithPolyAttr(MtxFx43 *matrix, s32 firstWord, s32 secondWord, s32 thirdWord,
                                               u8 polyAttrValue) {
    (void) &gUnreadOne;
    s32 threeWords[3];
    NNSG3dResMat *materialSet;
    NNSG3dResMatData *materialData;
    threeWords[0] = firstWord;
    threeWords[1] = secondWord;
    threeWords[2] = thirdWord;
    materialSet = PTR_AT(NNSG3dResMat, mModelResource, mModelResource->mOfsMat);
    NNSG3dResDictEntryHeader *firstEntryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
    materialData = PTR_AT(NNSG3dResMatData, materialSet, firstEntryHeader->mUnk_04);
    materialData->mPolyAttr &= 0xc0e0ff0f;
    materialData->mPolyAttr |= (polyAttrValue << 16) | 0x70;
    gScratchMatrix = *matrix;
    gScratchMatrix.mRows[3].y += 0x2000;
    DrawMaterialShape(&gScratchMatrix, 1, threeWords, 0, 0);
    NNSG3dResDictEntryHeader *secondEntryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
    materialData = PTR_AT(NNSG3dResMatData, materialSet, secondEntryHeader->mUnk_04);
    materialData->mPolyAttr &= 0xc0ffff0f;
    materialData->mPolyAttr |= 0x010000b0;
    DrawMaterialShape(&gScratchMatrix, 1, threeWords, 0, 0);
}
