#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/file_slot.h"
#include "ov052/settings_screen.h"
#include "main/archive_slots.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "ov052/two_player_course_intro_screen.h"
#include "matrix_4x3_basic_2.h"
#include "model_draw_state.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "parent_start_and_heap_forwarding.h"
#include "render_object_animation_objects.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_resources.h"
#include "geometry_buffer_op_write.h"
#include "fixed_vector_math_3.h"
#include "animation_object_calc.h"

ModelRenderBase::ModelRenderBase() {}

ModelRenderBase::~ModelRenderBase() {}

NNSG3dResMdl *FindModelAndTexture(NNSG3dResFileHeader *modelFileData, u32 modelIndex, NNSG3dResTex **textureOut) {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResDictEntryHeader *entryHeader;
    NNSG3dResMdl *model;
    if (modelFileData == NULL) {
        return NULL;
    }
    modelSet = NNS_G3dGetMdlSet(modelFileData);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * modelIndex)->mUnk_04);
    *textureOut = NNS_G3dGetTex(modelFileData);
    return model;
}

void NopReleaseG3d(void) {}

void InitG3d(void) {
    NNS_G3dInit();
}

BOOL TryReadTextureImageParam(NNSG3dResTex *texture, u32 textureIndex, u32 *imageParamOut) {
    NNSG3dResDictEntryHeader *entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &texture->mDict, texture->mDict.mOfsEntry);
    u32 *entryData = (u32 *) (entryHeader->mData + entryHeader->mSizeUnit * textureIndex);
    u32 imageParam;
    if (entryData != NULL) {
        imageParam = *entryData;
        *imageParamOut =
            imageParam + (((imageParam & 0x1c000000) != 0x14000000) ? (texture->mTexInfo.mVramKey & 0xffff)
                                                                    : (texture->mTex4x4Info.mVramKey & 0xffff));
        return TRUE;
    }
    return FALSE;
}

BOOL TryReadTexturePaletteBase(NNSG3dResTex *texture, u32 paletteIndex, u32 *paletteBaseOut) {
    NNSG3dResDict *paletteDict = PTR_AT(NNSG3dResDict, texture, texture->mPlttInfo.mOfsDict);
    NNSG3dResDictEntryHeader *entryHeader = PTR_AT(NNSG3dResDictEntryHeader, paletteDict, paletteDict->mOfsEntry);
    u16 *entryData = (u16 *) (entryHeader->mData + entryHeader->mSizeUnit * paletteIndex);
    u32 entryValue;
    u32 vramKeyLow;
    if (entryData != NULL) {
        entryValue = entryData[0];
        vramKeyLow = texture->mPlttInfo.mVramKey & 0xffff;
        if ((entryData[1] & 1) == 0) {
            vramKeyLow >>= 1;
            entryValue = (entryValue << 15) >> 16;
        }
        *paletteBaseOut = entryValue + vramKeyLow;
        return TRUE;
    }
    return FALSE;
}

ModelRender::ModelRender() {
    mModelResource = NULL;
    mTextureResource = NULL;
}

ModelRender::~ModelRender() {}

BOOL ModelRender::InitModelRenderObject(NNSG3dResFileHeader *modelFileData, u32 modelIndex, s32 polygonId) {
    mModelResource = FindModelAndTexture(modelFileData, modelIndex, &mTextureResource);
    if (mModelResource == NULL) {
        return FALSE;
    }
    NNS_G3dRenderObjInit(&mRenderObject, mModelResource);
    mRenderObject.mPtrUser = NULL;
    NNS_G3dMdlSetMdlPolygonIDAll(mModelResource, polygonId);
    CombineOrClearAllMaterialFlags(mModelResource, 0, 0x80);
    CombineOrClearAllMaterialFlags(mModelResource, 0, 0x400);
    return TRUE;
}

void ModelRender::func_v2() {}

void ModelRender::DrawRenderObject() {
    NNS_G3dDraw(&mRenderObject);
}

void ModelRender::FlushGlobalState() {
    ((void (*)(ModelRender *)) NNS_G3dGlbFlushP)(this);
}

void ModelRender::DrawWithScale(Vec3 *scale) {
    MI_Copy36B(&mDrawMatrix, &NNS_G3dGlb.mPrmBaseRot);
    NNS_G3dGlb.mFlag &= ~0xa4;
    NNS_G3dGlbSetBaseTrans(&mDrawMatrix.mRows[3]);
    if (scale != NULL) {
        NNS_G3dGlbSetBaseScale(scale);
    }
    FlushGlobalState();
    DrawRenderObject();
}

void ModelRender::DrawWithMatrixAndScale(MtxFx43 *matrix, Vec3 *scale) {
    MI_Copy36B(matrix, &NNS_G3dGlb.mPrmBaseRot);
    NNS_G3dGlb.mFlag &= ~0xa4;
    NNS_G3dGlbSetBaseTrans(&matrix->mRows[3]);
    if (scale != NULL) {
        NNS_G3dGlbSetBaseScale(scale);
    }
    FlushGlobalState();
    DrawRenderObject();
}

void ModelRender::DrawWithoutTransformSetup() {
    DrawRenderObject();
}

void ModelRender::SetRenderObjectCallback(NNSG3dSbcCallBackFunc callbackFn, u8 *callbackData, u8 commandId,
                                          u32 callTiming) {
    NNS_G3dRenderObjSetCallBack(&mRenderObject, callbackFn, callbackData, commandId, callTiming);
}

NNSG3dResMatData *ModelRender::GetMatData(u32 matIndex) {
    NNSG3dResMat *matBlock = PTR_AT(NNSG3dResMat, mModelResource, mModelResource->mOfsMat);
    NNSG3dResDictEntryHeader *entryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &matBlock->mDict, matBlock->mDict.mOfsEntry);
    return PTR_AT(NNSG3dResMatData, matBlock,
                  PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * matIndex)->mUnk_04);
}

NNSG3dResMat *ModelRender::GetMatBlock() {
    return PTR_AT(NNSG3dResMat, mModelResource, mModelResource->mOfsMat);
}

s32 ModelRender::GetMatIndexByName(u8 *name) {
    return NNS_G3dGetResDictIdxByName(&GetMatBlock()->mDict, (struct Unk0205a390K *) name);
}

NNSG3dResDict *ModelRender::GetNodeDict() {
    return &mModelResource->mNodeInfo;
}

s32 ModelRender::GetNodeIndexByName(u8 *name) {
    return NNS_G3dGetResDictIdxByName(GetNodeDict(), (struct Unk0205a390K *) name);
}

BOOL TryGetNodeMatrixFromDict(NNSG3dResDict *nodeDict, s32 nodeIndex, MtxFx43 *matrixOut) {
    NNSG3dResDictEntryHeader *entryHeader = PTR_AT(NNSG3dResDictEntryHeader, nodeDict, nodeDict->mOfsEntry);
    s32 entryField =
        (*(u16 *) PTR_AT(u8, nodeDict,
                         PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * nodeIndex)->mUnk_04) &
         0xf800) >>
        11;
    s32 commandParam;
    if (entryField == 31) {
        return FALSE;
    }
    commandParam = entryField;
    NNS_G3dGeBufferOP_N(0x14, &commandParam, 1);
    NNS_G3dGetCurrentMtx(matrixOut, NULL);
    MTX_Concat43(matrixOut, NNS_G3dGlbGetInvV(), matrixOut);
    return TRUE;
}

BOOL ModelRender::TryGetNodeMatrix(s32 nodeIndex, MtxFx43 *matrixOut) {
    return TryGetNodeMatrixFromDict(&mModelResource->mNodeInfo, nodeIndex, matrixOut);
}

BOOL ModelRender::TryGetNodePosition(s32 nodeIndex, Vector *nodePosition) {
    MtxFx43 nodeMatrix;
    if (TryGetNodeMatrixFromDict(&mModelResource->mNodeInfo, nodeIndex, &nodeMatrix) == 0) {
        return FALSE;
    }
    s32 z = nodeMatrix.mRows[3].z;
    s32 y = nodeMatrix.mRows[3].y;
    s32 x = nodeMatrix.mRows[3].x;
    nodePosition->x = x;
    nodePosition->y = y;
    nodePosition->z = z;
    return TRUE;
}

BOOL ModelRender::TryRestoreNodeMatrix(s32 nodeIndex) {
    NNSG3dResDict *nodeInfo = &mModelResource->mNodeInfo;
    NNSG3dResDictEntryHeader *entryHeader = PTR_AT(NNSG3dResDictEntryHeader, nodeInfo, nodeInfo->mOfsEntry);
    s32 entryField =
        (*(u16 *) PTR_AT(u8, nodeInfo,
                         PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * nodeIndex)->mUnk_04) &
         0xf800) >>
        11;
    s32 commandParam;
    if (entryField == 31) {
        return FALSE;
    }
    commandParam = entryField;
    NNS_G3dGeBufferOP_N(0x14, &commandParam, 1);
    return TRUE;
}

ModelRenderAnimation::ModelRenderAnimation() {
    mAnimationObject = NULL;
    mAnimationIndex = 0;
    mFrameIndexCounter.mFramePosition = 0;
    mFrameIndexCounter.mSpeedPerCall = 0x1000;
}

ModelRenderAnimation::~ModelRenderAnimation() {}

BOOL ModelRenderAnimation::TryInitModelAndAnm(NNSG3dResFileHeader *modelFile, NNSG3dResFileHeader *animationFile,
                                              u32 modelIndex, s32 animationIndex, s32 polygonId) {
    AnimationResource *animationResource;
    if (InitModelRenderObject(modelFile, modelIndex, polygonId) == 0) {
        return FALSE;
    }
    mAnimationFile = animationFile;
    if (mAnimationFile == NULL) {
        return FALSE;
    }
    animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    if (animationResource == NULL) {
        return FALSE;
    }
    mAnimationObject =
        (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(NNS_G3dAnmObjCalcSizeRequired(animationResource, mModelResource));
    if (mAnimationObject == NULL) {
        return FALSE;
    }
    mAnimationIndex = animationIndex;
    NNS_G3dAnmObjInit(mAnimationObject, animationResource, mModelResource, NULL);
    mFrameIndexCounter.ResetFrameCounter(animationResource->mFrameCount, 0, 0x1000, 0);
    NNS_G3dRenderObjAddAnmObj(&mRenderObject, mAnimationObject);
    return TRUE;
}

void ModelRenderAnimation::DrawWithScale(Vec3 *scale) {
    mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    ModelRender::DrawWithScale(scale);
}

void ModelRenderAnimation::DrawWithMatrixAndScale(MtxFx43 *matrix, Vec3 *scale) {
    mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    ModelRender::DrawWithMatrixAndScale(matrix, scale);
}

void ModelRenderAnimation::DrawWithoutTransformSetup() {
    mAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    ModelRender::DrawWithoutTransformSetup();
}

void ModelRenderAnimation::StartAnimation(s32 animationIndex, s32 counterFlags, s32 animationSpeed, u16 startFrame) {
    AnimationResource *animationResource;
    if (mAnimationIndex == animationIndex) {
        mFrameIndexCounter.ReplaceClampBits(counterFlags);
        mFrameIndexCounter.mSpeedPerCall = animationSpeed;
        return;
    }
    NNS_G3dRenderObjRemoveAnmObj(&mRenderObject, mAnimationObject);
    mAnimationIndex = animationIndex;
    animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    NNS_G3dAnmObjInit(mAnimationObject, animationResource, mModelResource, NULL);
    mFrameIndexCounter.ResetFrameCounter(animationResource->mFrameCount, counterFlags, animationSpeed, startFrame);
    NNS_G3dRenderObjAddAnmObj(&mRenderObject, mAnimationObject);
}

ModelRenderAnimationBlend::ModelRenderAnimationBlend() {
    s32 i;
    for (i = 0; i < 2; i++) {
        mAnimationEntries[i].mAnimationObject = NULL;
        mAnimationEntries[i].mAdded = 0;
    }
    mAnimationIndex = 0;
    mPreviousAnimationIndex = 0;
    mCurrentEntryIndex = 0;
    mPreviousEntryIndex = 0;
    mFrameIndexCounter.mFramePosition = 0;
    mFrameIndexCounter.mSpeedPerCall = 0x1000;
    mBlendRatio = 0x1000;
}

ModelRenderAnimationBlend::~ModelRenderAnimationBlend() {}

BOOL ModelRenderAnimationBlend::TryInitModelAndAnmEntries(NNSG3dResFileHeader *modelFile,
                                                          NNSG3dResFileHeader *animationFile, u32 modelIndex,
                                                          s32 animationIndex, s32 polygonId) {
    s32 i;
    AnimationResource *animationResource;
    u32 animationObjectSize;
    if (InitModelRenderObject(modelFile, modelIndex, polygonId) == 0) {
        return FALSE;
    }
    mAnimationFile = animationFile;
    if (mAnimationFile == NULL) {
        return FALSE;
    }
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
    mAnimationIndex = animationIndex;
    mFrameIndexCounter.ResetFrameCounter(animationResource->mFrameCount, 0, 0x1000, 0);
    AddAnimationObjectEntry(&mAnimationEntries[mCurrentEntryIndex]);
    return TRUE;
}

void ModelRenderAnimationBlend::AddAnimationObjectEntry(AnimationObjectEntry *entry) {
    NNS_G3dRenderObjAddAnmObj(&mRenderObject, entry->mAnimationObject);
    entry->mAdded = 1;
}

void ModelRenderAnimationBlend::RemoveAnimationObjectEntry(AnimationObjectEntry *entry) {
    if (entry->mAdded == 0) {
        return;
    }
    NNS_G3dRenderObjRemoveAnmObj(&mRenderObject, entry->mAnimationObject);
    entry->mAdded = 0;
}

void ModelRenderAnimationBlend::DrawWithScale(Vec3 *scale) {
    NNSG3dAnmObj *currentAnimationObject = mAnimationEntries[mCurrentEntryIndex].mAnimationObject;
    NNSG3dAnmObj *previousAnimationObject = mAnimationEntries[mPreviousEntryIndex].mAnimationObject;
    currentAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    currentAnimationObject->mRatio = mBlendRatio;
    previousAnimationObject->mRatio = 0x1000 - mBlendRatio;
    ModelRender::DrawWithScale(scale);
}

void ModelRenderAnimationBlend::DrawWithMatrixAndScale(MtxFx43 *matrix, Vec3 *scale) {
    NNSG3dAnmObj *currentAnimationObject = mAnimationEntries[mCurrentEntryIndex].mAnimationObject;
    NNSG3dAnmObj *previousAnimationObject = mAnimationEntries[mPreviousEntryIndex].mAnimationObject;
    currentAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    currentAnimationObject->mRatio = mBlendRatio;
    previousAnimationObject->mRatio = 0x1000 - mBlendRatio;
    ModelRender::DrawWithMatrixAndScale(matrix, scale);
}

void ModelRenderAnimationBlend::DrawWithoutTransformSetup() {
    NNSG3dAnmObj *currentAnimationObject = mAnimationEntries[mCurrentEntryIndex].mAnimationObject;
    NNSG3dAnmObj *previousAnimationObject = mAnimationEntries[mPreviousEntryIndex].mAnimationObject;
    currentAnimationObject->mFrame = mFrameIndexCounter.mFramePosition;
    currentAnimationObject->mRatio = mBlendRatio;
    previousAnimationObject->mRatio = 0x1000 - mBlendRatio;
    ModelRender::DrawWithoutTransformSetup();
}

void ModelRenderAnimationBlend::AdvanceAnimationBlend() {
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

void ModelRenderAnimationBlend::StartAnimationBlend(s32 animationIndex, s32 blendCallsMinusOne, s32 counterFlags,
                                                    s32 animationSpeed, u16 startFrame) {
    AnimationResource *animationResource;
    if (mAnimationIndex == animationIndex) {
        mFrameIndexCounter.ReplaceClampBits(counterFlags);
        mFrameIndexCounter.mSpeedPerCall = animationSpeed;
        return;
    }
    if (mPreviousAnimationIndex == animationIndex && mBlendRatio != 0x1000) {
        mBlendRatio = mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio;
    } else {
        mBlendRatio = 0;
    }
    mPreviousAnimationIndex = mAnimationIndex;
    mAnimationIndex = animationIndex;
    mPreviousEntryIndex = mCurrentEntryIndex;
    mCurrentEntryIndex = (mCurrentEntryIndex + 1) & 1;
    RemoveAnimationObjectEntry(&mAnimationEntries[mCurrentEntryIndex]);
    animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    NNS_G3dAnmObjInit(mAnimationEntries[mCurrentEntryIndex].mAnimationObject, animationResource, mModelResource, NULL);
    mFrameIndexCounter.ResetFrameCounter(animationResource->mFrameCount, counterFlags, animationSpeed, startFrame);
    AddAnimationObjectEntry(&mAnimationEntries[mCurrentEntryIndex]);
    if (blendCallsMinusOne <= 0) {
        mBlendRatio = 0x1000;
        RemoveAnimationObjectEntry(&mAnimationEntries[mPreviousEntryIndex]);
        return;
    }
    mBlendRatioPerCall = FX_Div(0x1000, (blendCallsMinusOne + 1) << 12);
    mAnimationEntries[mCurrentEntryIndex].mAnimationObject->mRatio = mBlendRatio;
    mAnimationEntries[mPreviousEntryIndex].mAnimationObject->mRatio = 0x1000 - mBlendRatio;
}

AnimationHolderBase::AnimationHolderBase() {
    mRenderObject = NULL;
    mModelResource = NULL;
    mTextureResource = NULL;
    mAnimationFile = NULL;
    mAnimationObject = NULL;
}

AnimationHolderBase::~AnimationHolderBase() {}

BOOL AnimationHolder::InitAnimationObject(NNSG3dRenderObj *renderObject, NNSG3dResFileHeader *animationFileData,
                                          s32 animationIndex, NNSG3dResTex *textureResource) {
    AnimationResource *animationResource;

    mAnimationFile = animationFileData;
    if (mAnimationFile == NULL) {
        return FALSE;
    }
    animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    if (animationResource == NULL) {
        return FALSE;
    }
    mRenderObject = renderObject;
    mModelResource = renderObject->mResMdl;
    mTextureResource = textureResource;
    mAnimationObject =
        (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(NNS_G3dAnmObjCalcSizeRequired(animationResource, mModelResource));
    if (mAnimationObject == NULL) {
        return FALSE;
    }
    mAnimationIndex = animationIndex;
    NNS_G3dAnmObjInit(mAnimationObject, animationResource, mModelResource, mTextureResource);
    mFrameCount = animationResource->mFrameCount;
    NNS_G3dRenderObjAddAnmObj(mRenderObject, mAnimationObject);
    return TRUE;
}

void AnimationHolder::SetupAnimationAndFrame(s32 animationIndex, s32 frame) {
    if (animationIndex != mAnimationIndex) {
        RemoveAnimationObject();
        if (TryInitAnimationByIndex(animationIndex)) {
            AddAnimationObject();
        }
    }
    mAnimationObject->mFrame = frame << 12;
}

BOOL AnimationHolder::TryInitAnimationByIndex(s32 animationIndex) {
    AnimationResource *animationResource;

    mAnimationIndex = animationIndex;
    animationResource = (AnimationResource *) GetFileEntryByIndex(mAnimationFile, animationIndex);
    if (animationResource == NULL) {
        return FALSE;
    }
    NNS_G3dAnmObjInit(mAnimationObject, animationResource, mModelResource, mTextureResource);
    mFrameCount = animationResource->mFrameCount;
    return TRUE;
}

void AnimationHolder::AddAnimationObject() {
    NNS_G3dRenderObjAddAnmObj(mRenderObject, mAnimationObject);
}

void AnimationHolder::RemoveAnimationObject() {
    NNS_G3dRenderObjRemoveAnmObj(mRenderObject, mAnimationObject);
}

AnimationHolder::AnimationHolder() {}

AnimationHolder::~AnimationHolder() {}

BOOL AnimationHolder::InitAnimationObjectAndCounter(NNSG3dRenderObj *renderObject, NNSG3dResFileHeader *animationFile,
                                                    s32 animationIndex, NNSG3dResTex *textureResource) {
    if (!InitAnimationObject(renderObject, animationFile, animationIndex, textureResource)) {
        return FALSE;
    }
    mFrameCounter.ResetFrameCounter(mFrameCount, 0, 0x1000, 0);
    return TRUE;
}

void AnimationHolder::StartAnimation(s32 animationIndex, u32 counterFlags, s32 animationSpeed, u16 startFrame) {
    if (animationIndex == mAnimationIndex) {
        mFrameCounter.ReplaceClampBits(counterFlags);
        mFrameCounter.mSpeedPerCall = animationSpeed;
        return;
    }
    RemoveAnimationObject();
    if (TryInitAnimationByIndex(animationIndex)) {
        AddAnimationObject();
    }
    mFrameCounter.ResetFrameCounter(mFrameCount, counterFlags, animationSpeed, startFrame);
}

void AnimationHolder::AdvanceAnimationFrame() {
    mFrameCounter.AdvanceFrame();
    mAnimationObject->mFrame = mFrameCounter.mFramePosition;
}

void AnimationHolder::SetFrameIndex(s32 frame) {
    mFrameCounter.mFramePosition = frame << 12;
    mAnimationObject->mFrame = mFrameCounter.mFramePosition;
}

TextureHolder::TextureHolder() {}

TextureHolder::~TextureHolder() {}

BOOL TextureHolder::LocateTexture(NNSG3dResFileHeader *textureFileData) {
    if (textureFileData == NULL) {
        return FALSE;
    }
    mTextureResource = NNS_G3dGetTex(textureFileData);
    return mTextureResource != NULL;
}

BOOL TextureHolder::TryReadImageParam(u32 *imageParamOut, u32 textureIndex) {
    return TryReadTextureImageParam(mTextureResource, textureIndex, imageParamOut) != 0;
}

BOOL TextureHolder::TryReadPaletteBase(u32 *paletteBaseOut, u32 paletteIndex) {
    return TryReadTexturePaletteBase(mTextureResource, paletteIndex, paletteBaseOut) != 0;
}

const u32 gArchiveSlotByEntryArchiveIndex[5] = {2, 1, 4, 6, 3};

void LoadEntryArchiveSlot(void) {
    TryLoadArchiveSlotNegativeAlignment(gArchiveSlotByEntryArchiveIndex[GetEntryArchiveIndex()], NULL);
}

void UnloadEntryArchiveSlot(void) {
    UnloadArchiveSlot(gArchiveSlotByEntryArchiveIndex[GetEntryArchiveIndex()]);
}
