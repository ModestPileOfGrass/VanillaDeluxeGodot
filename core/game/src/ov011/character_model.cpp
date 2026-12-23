#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "main/frame_counter.h"
#include "main/slot_players.h"
#include "main/textured_strip.h"
#include "ov011/common.h"
#include "model_material_set.h"
#include "parent_start_and_heap_forwarding.h"
#include "render_object_animation_objects.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "geometry_buffer_op_write.h"
#include "matrix_copy_43_to_44_and_identity.h"
#include "fixed_vector_math_3.h"
#include "linked_list_ops.h"

inline void *ModelRender::operator new(__SIZE_TYPE__ size) {
    return ForwardAllocFromCurrentHeap(size);
}

const u32 gBodyModelFileIdByCharacter[2] = {0xc52c06dc, 0xc52606d6};
const u16 gPartTexPlttBaseOffsets[4] = {0x0, 0x20, 0x0, 0x20};
const u32 gBodyModelIndexBySet[2] = {0x0, 0x1};
const u16 gBodyTexPlttBaseOffsets[4] = {0x0, 0x20, 0x40, 0x60};
u32 gBodyMatTexImageParamIndices[2][2] = {{0x0, 0x1}, {0x10, 0x11}};
const u32 gPartHighTexPlttBaseIndices[2][2] = {{0x4, 0x5}, {0xa, 0xb}};
const u32 gPartModelIndexByCharacterSet[2][2] = {{0x0, 0x1}, {0x0, 0x1}};
const u32 gPartNoFlagsTexPlttBaseIndices[2][2] = {{0x2, 0x3}, {0x8, 0x9}};
const u32 gBodyTexPlttBaseIndices[2][2] = {{0x0, 0x1}, {0x6, 0x7}};
const u32 gPartModelFileIdByCharacter[2][4] = {{0xc52a06d9, 0xc52b06da, 0xc52806d7, 0xc52906d8},
                                               {0xc52406d3, 0xc52506d4, 0xc52206d1, 0xc52306d2}};
u32 gPartMatTexImageParamIndexBases[2][2][4] = {{{0x2, 0x6, 0xa, 0xe}, {0x4, 0x8, 0xa, 0xe}},
                                                {{0x12, 0x16, 0x1a, 0x1e}, {0x14, 0x18, 0x1a, 0x1e}}};
u16 gMatTexPlttBases[2];
u32 gMatTexImageParams[2];

CharacterModel::CharacterModel() {
    MtxFx43 *nodeMatrix;
    s32 i;

    mCurrentAnimationIndex = 0;
    mOverlayFirstMapIndex = -1;
    mIsOverlayOn = 0;
    mBlendRatio = 0x1000;
    mCharacterIndex = 0;
    mBodyIndex = 0;
    mPartIndex = CHARACTER_MODEL_PART_NO_FLAGS;
    mPartFrameCounter.ResetFrameCounter(0, 0, 0, 0);
    nodeMatrix = mNodeMatrices;
    for (i = 0; i < 10; i++) {
        MTX_Identity43_(nodeMatrix);
        nodeMatrix++;
    }
}

CharacterModel::~CharacterModel() {}

BOOL CharacterModel::TryInitModels(u8 characterIndex, u32 animationFileId) {
    mCharacterIndex = characterIndex;
    if (TryInitBodyModelsAndAnimation(animationFileId) == 0) {
        return FALSE;
    }
    if (TryInitPartModels() == 0) {
        return FALSE;
    }
    if (mCapModel.TryInitModelAndAnm(mCharacterIndex) == 0) {
        return FALSE;
    }
    if (mShellModel.TryInitModelRenderObject() == 0) {
        return FALSE;
    }
    SetRenderCallback(SetNodeTranslationAndRotateZ);
    return TRUE;
}

BOOL CharacterModel::TryInitBodyModelsAndAnimation(u32 animationFileId) {
    s32 i;
    AnimationResource *animation;
    ModelRender *bodyModel;
    NNSG3dResMdl *modelRes;
    u32 animationSize;
    s32 j;
    NNSG3dAnmObj *animationObject;
    NNSG3dResFileHeader *fileData;

    for (i = 0; i < 2; i++) {
        mModelSets[i].mBodyModel = new ModelRender();
        if (mModelSets[i].mBodyModel == NULL) {
            return FALSE;
        }
        if (mModelSets[i].mBodyModel->InitModelRenderObject(
                FindSlotFileData(gBodyModelFileIdByCharacter[mCharacterIndex]), gBodyModelIndexBySet[i], 1) == 0) {
            return FALSE;
        }
        if (mModelSets[i].mBodyModel->mModelResource->mInfo.mFirstUnusedMtxStackID > 30) {
            return FALSE;
        }
        CombineOrClearPolyAttrMasks(mModelSets[i].mBodyModel->mModelResource, 1, 0x30);
    }
    bodyModel = mModelSets[mBodyIndex].mBodyModel;
    modelRes = bodyModel->mModelResource;
    fileData = FindSlotFileData(animationFileId);
    if (fileData == NULL) {
        return FALSE;
    }
    animation = (AnimationResource *) GetFileEntryByIndex(fileData, 0);
    if (animation == NULL) {
        return FALSE;
    }
    animationSize = NNS_G3dAnmObjCalcSizeRequired(animation, modelRes);
    for (j = 0; j < 2; j++) {
        mBodyAnimationObjects[j] = (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(animationSize);
        if (mBodyAnimationObjects[j] == NULL) {
            return FALSE;
        }
        NNS_G3dAnmObjInit(mBodyAnimationObjects[j], animation, modelRes, NULL);
    }
    animationObject = mBodyAnimationObjects[mCurrentAnimationIndex];
    NNS_G3dRenderObjAddAnmObj(&bodyModel->mRenderObject, animationObject);
    mBodyFrameCounter.ResetFrameCounter(animation->mFrameCount, 0, 0x1000, 0);
    mSavedMapData = (u16 *) AllocBufferFromCurrentHeap(animationObject->mNumMapData * 2);
    if (mSavedMapData == NULL) {
        return FALSE;
    }
    for (j = 0; j < animationObject->mNumMapData; j++) {
        mSavedMapData[j] = animationObject->mMapData[j];
    }
    mBodyAnimation = animation;
    mPrevBodyAnimation = NULL;
    mOverlayAnimationObject = (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(animationSize);
    if (mOverlayAnimationObject == NULL) {
        return FALSE;
    }
    NNS_G3dAnmObjInit(mOverlayAnimationObject, animation, modelRes, NULL);
    mOverlayFrameCounter.ResetFrameCounter(animation->mFrameCount, 0, 0x1000, 0);
    mOverlayAnimation = animation;
    return TRUE;
}

BOOL CharacterModel::TryInitPartModels() {
    u32 i;
    u32 j;
    ModelRender *unusedModelFirst;
    ModelRender *unusedModelSecond;
    NNSG3dResMdl *modelRes;
    AnimationResource *animation;
    NNSG3dResFileHeader *fileData;
    u32 modelIndex;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            mModelSets[i].mPartModels[j] = new ModelRender();
            if (mModelSets[i].mPartModels[j] == NULL) {
                return FALSE;
            }
            if (j < 3) {
                modelIndex = gPartModelIndexByCharacterSet[mCharacterIndex][i];
            } else {
                modelIndex = 0;
            }
            if (mModelSets[i].mPartModels[j]->InitModelRenderObject(
                    FindSlotFileData(gPartModelFileIdByCharacter[mCharacterIndex][j]), modelIndex, 1) == 0) {
                return FALSE;
            }
            NNS_G3dMdlSetMdlPolygonIDAll(mModelSets[i].mPartModels[j]->mModelResource, 1);
            CombineOrClearPolyAttrMasks(mModelSets[i].mPartModels[j]->mModelResource, 1, 0x30);
        }
    }
    modelRes = mModelSets[0].mPartModels[0]->mModelResource;
    fileData = FindSlotFileData(gTexturePatternFileIdByCharacter[mCharacterIndex]);
    if (fileData == NULL) {
        return FALSE;
    }
    animation = (AnimationResource *) GetFileEntryByIndex(fileData, 0);
    if (animation == NULL) {
        return FALSE;
    }
    mPartAnimationObject =
        (NNSG3dAnmObj *) AllocBufferFromCurrentHeap(NNS_G3dAnmObjCalcSizeRequired(animation, modelRes));
    if (mPartAnimationObject == NULL) {
        return FALSE;
    }
    mPartAnimation = NULL;
    StartPartAnimation(animation, 0, 0x1000, 0);
    return TRUE;
}

void CharacterModel::SetRenderCallback(NNSG3dSbcCallBackFunc renderCallback) {
    s32 i;

    for (i = 0; i < 2; i++) {
        mModelSets[i].mBodyModel->SetRenderObjectCallback(renderCallback, NULL, 6, 2);
    }
}

void CharacterModel::SetRenderUserData(void *userData) {
    s32 i;

    for (i = 0; i < 2; i++) {
        mModelSets[i].mBodyModel->mRenderObject.mPtrUser = userData;
    }
}

void CharacterModel::Draw(MtxFx43 *matrix, Vector *scale, u32 paletteRow, BOOL drawFlag, u32 diffuseColor,
                          u32 ambientColor, BOOL drawUntexturedPass) {
    NNSG3dResMatData *bodyMatData;
    NNSG3dResMatData *partMatData0;
    NNSG3dResMatData *partMatData2;
    CharacterModelSet *modelSet;
    ModelRender *bodyModel;
    ModelRender *partModel;
    NNSG3dAnmObj *currentAnimationObject;
    NNSG3dAnmObj *otherAnimationObject;
    u32 untexturedFirstRestoreSlot;
    u32 untexturedFirstStoreSlot;
    u32 untexturedSecondRestoreSlot;
    u32 untexturedSecondStoreSlot;
    u32 texturedFirstRestoreSlot;
    u32 texturedFirstStoreSlot;
    u32 texturedSecondRestoreSlot;
    u32 texturedSecondStoreSlot;
    u32 capRestoreSlot;
    u32 shellRestoreSlot;

    if (drawUntexturedPass != 0) {
        paletteRow = 3;
    }
    bodyMatData = mModelSets[mBodyIndex].mBodyModel->GetMatData(0);
    bodyMatData->mTexPlttBase =
        gBodyTexPlttBaseOffsets[paletteRow] + GetMatTexPlttBase(gBodyTexPlttBaseIndices[mCharacterIndex][mBodyIndex]);
    modelSet = &mModelSets[mBodyIndex];
    currentAnimationObject = mBodyAnimationObjects[mCurrentAnimationIndex];
    otherAnimationObject = mBodyAnimationObjects[mCurrentAnimationIndex ^ 1];
    bodyModel = modelSet->mBodyModel;
    if ((u8) (mDrawFlags & CHARACTER_MODEL_DRAW_FLAG_PART_LOW) != 0 ||
        (u8) (mDrawFlags & CHARACTER_MODEL_DRAW_FLAG_CAP) != 0) {
        if ((u8) (mDrawFlags & CHARACTER_MODEL_DRAW_FLAG_PART_HIGH) != 0) {
            mPartIndex = CHARACTER_MODEL_PART_LOW_OR_CAP_AND_HIGH;
        } else {
            mPartIndex = CHARACTER_MODEL_PART_LOW_OR_CAP;
        }
    } else {
        if ((u8) (mDrawFlags & CHARACTER_MODEL_DRAW_FLAG_PART_HIGH) != 0) {
            mPartIndex = CHARACTER_MODEL_PART_HIGH;
        } else {
            mPartIndex = CHARACTER_MODEL_PART_NO_FLAGS;
        }
    }
    partModel = modelSet->mPartModels[mPartIndex];
    switch (mPartIndex) {
        case CHARACTER_MODEL_PART_NO_FLAGS:
            partMatData0 = mModelSets[mBodyIndex].mPartModels[mPartIndex]->GetMatData(1);
            partMatData0->mTexPlttBase = gPartTexPlttBaseOffsets[paletteRow] +
                                         GetMatTexPlttBase(gPartNoFlagsTexPlttBaseIndices[mCharacterIndex][mBodyIndex]);
            break;
        case CHARACTER_MODEL_PART_HIGH:
            partMatData2 = mModelSets[mBodyIndex].mPartModels[mPartIndex]->GetMatData(1);
            partMatData2->mTexPlttBase = gPartTexPlttBaseOffsets[paletteRow] +
                                         GetMatTexPlttBase(gPartHighTexPlttBaseIndices[mCharacterIndex][mBodyIndex]);
            break;
    }
    bodyModel->mDrawMatrix = *matrix;
    if (drawFlag != 0) {
        bodyModel->mRenderObject.mFlag |= 4;
        partModel->mRenderObject.mFlag |= 4;
    } else {
        bodyModel->mRenderObject.mFlag &= ~4;
        partModel->mRenderObject.mFlag &= ~4;
    }
    CombineOrClearAllMaterialFlags(bodyModel->mModelResource, 1, 0x40);
    CombineOrClearAllMaterialFlags(bodyModel->mModelResource, 1, 0x80);
    NNS_G3dMdlSetMdlDiffAll(bodyModel->mModelResource, diffuseColor);
    NNS_G3dMdlSetMdlAmbAll(bodyModel->mModelResource, ambientColor);
    CombineOrClearAllMaterialFlags(partModel->mModelResource, 1, 0x40);
    CombineOrClearAllMaterialFlags(partModel->mModelResource, 1, 0x80);
    NNS_G3dMdlSetMdlDiffAll(partModel->mModelResource, diffuseColor);
    NNS_G3dMdlSetMdlAmbAll(partModel->mModelResource, ambientColor);
    currentAnimationObject->mFrame = mBodyFrameCounter.mFramePosition;
    currentAnimationObject->mRatio = mBlendRatio;
    otherAnimationObject->mRatio = 0x1000 - mBlendRatio;
    if (drawUntexturedPass != 0) {
        SetBodyPolygonModeTwo(bodyModel);
        bodyModel->DrawWithScale(scale);
        SetBodyPolygonModeZero(bodyModel);
        untexturedFirstRestoreSlot = 8;
        NNS_G3dGeBufferOP_N(20, &untexturedFirstRestoreSlot, 1);
        untexturedFirstStoreSlot = 30;
        NNS_G3dGeBufferOP_N(19, &untexturedFirstStoreSlot, 1);
        untexturedSecondRestoreSlot = 0;
        NNS_G3dGeBufferOP_N(20, &untexturedSecondRestoreSlot, 1);
        untexturedSecondStoreSlot = 29;
        NNS_G3dGeBufferOP_N(19, &untexturedSecondStoreSlot, 1);
        RefreshNodeMatrices();
        bodyModel->TryRestoreNodeMatrix(15);
        SetPartPolygonModeTwo(partModel);
        partModel->DrawWithoutTransformSetup();
        SetPartPolygonModeZero(partModel);
    } else {
        bodyModel->DrawWithScale(scale);
        texturedFirstRestoreSlot = 8;
        NNS_G3dGeBufferOP_N(20, &texturedFirstRestoreSlot, 1);
        texturedFirstStoreSlot = 30;
        NNS_G3dGeBufferOP_N(19, &texturedFirstStoreSlot, 1);
        texturedSecondRestoreSlot = 0;
        NNS_G3dGeBufferOP_N(20, &texturedSecondRestoreSlot, 1);
        texturedSecondStoreSlot = 29;
        NNS_G3dGeBufferOP_N(19, &texturedSecondStoreSlot, 1);
        RefreshNodeMatrices();
        bodyModel->TryRestoreNodeMatrix(15);
        if (mPartIndex < 2) {
            mPartAnimationObject->mFrame = mPartFrameCounter.mFramePosition;
            NNS_G3dRenderObjAddAnmObj(&partModel->mRenderObject, mPartAnimationObject);
            partModel->DrawWithoutTransformSetup();
            NNS_G3dRenderObjRemoveAnmObj(&partModel->mRenderObject, mPartAnimationObject);
        } else {
            partModel->DrawWithoutTransformSetup();
        }
    }
    if ((u8) (mDrawFlags & CHARACTER_MODEL_DRAW_FLAG_CAP) != 0) {
        capRestoreSlot = 29;
        NNS_G3dGeBufferOP_N(20, &capRestoreSlot, 1);
        mCapModel.Draw(drawFlag, GetAnimationFrameIndexFixed(), paletteRow, diffuseColor, ambientColor,
                       drawUntexturedPass);
    }
    if ((u8) (mDrawFlags & CHARACTER_MODEL_DRAW_FLAG_SHELL) != 0) {
        shellRestoreSlot = 30;
        NNS_G3dGeBufferOP_N(20, &shellRestoreSlot, 1);
        mShellModel.Draw(drawFlag, paletteRow, diffuseColor, ambientColor, drawUntexturedPass);
    }
}

void CharacterModel::SetBodyPolygonModeTwo(ModelRender *modelRender) {
    NNS_G3dMdlSetMdlPolygonModeAll(modelRender->mModelResource, 2);
}

void CharacterModel::SetPartPolygonModeTwo(ModelRender *modelRender) {
    NNS_G3dMdlSetMdlPolygonModeAll(modelRender->mModelResource, 2);
}

void CharacterModel::SetBodyPolygonModeZero(ModelRender *modelRender) {
    NNS_G3dMdlSetMdlPolygonModeAll(modelRender->mModelResource, 0);
}

void CharacterModel::SetPartPolygonModeZero(ModelRender *modelRender) {
    NNS_G3dMdlSetMdlPolygonModeAll(modelRender->mModelResource, 0);
}

static inline void SetMaterialTexImageParam(NNSG3dResMat *materialBlock, u32 entryIndex, u32 index) {
    NNSG3dResDictEntryHeader *entryHeader =
        PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    NNSG3dResMatData *matData =
        PTR_AT(NNSG3dResMatData, materialBlock, *(u32 *) (entryHeader->mData + entryHeader->mSizeUnit * entryIndex));
    matData->mTexImageParam = GetMatTexImageParam(index);
}
void CharacterModel::ApplyMaterialTextureIds() {
    NNSG3dResMat *materialBlock;
    u32 k;
    u32 j;
    NNSG3dResDictEntryHeader *entryHeader;
    u32 i;
    u32 indexBase;
    NNSG3dResMatData *matData;
    u32 *partIndexBases;
    u32 *bodyIndices;
    CharacterModelSet *modelSets;
    bodyIndices = gBodyMatTexImageParamIndices[mCharacterIndex];
    modelSets = mModelSets;
    for (i = 0; i < 2; i++) {
        materialBlock = modelSets[i].mBodyModel->GetMatBlock();
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        matData = PTR_AT(NNSG3dResMatData, materialBlock, entryHeader->mUnk_04);
        matData->mTexImageParam = GetMatTexImageParam(bodyIndices[i]);
        partIndexBases = gPartMatTexImageParamIndexBases[mCharacterIndex][i];
        for (j = 0; j < 4; j++) {
            materialBlock = modelSets[i].mPartModels[j]->GetMatBlock();
            indexBase = partIndexBases[j];
            for (k = 0; k < materialBlock->mDict.mNumEntry; k++) {
                SetMaterialTexImageParam(materialBlock, k, indexBase + k);
            }
        }
    }
}

void CharacterModel::StartBodyAnimation(AnimationResource *animation, s32 blendFrames, u32 counterFlags, s32 speed,
                                        u16 startFrame) {
    s32 previousIndex;
    ModelRender *bodyModel;
    NNSG3dResMdl *modelRes;
    s32 i;
    NNSG3dAnmObj *animationObject;

    if (mBodyAnimation == animation) {
        mBodyFrameCounter.ReplaceClampBits(counterFlags);
        mBodyFrameCounter.mSpeedPerCall = speed;
    } else {
        bodyModel = mModelSets[mBodyIndex].mBodyModel;
        modelRes = bodyModel->mModelResource;
        if (mBodyAnimation == mPrevBodyAnimation && mBlendRatio != 0x1000) {
            mBlendRatio = mBodyAnimationObjects[mCurrentAnimationIndex]->mRatio;
        } else {
            mBlendRatio = 0;
        }
        mPrevBodyAnimation = mBodyAnimation;
        mBodyAnimation = animation;
        previousIndex = mCurrentAnimationIndex;
        mCurrentAnimationIndex = previousIndex ^ 1;
        NNS_G3dRenderObjRemoveAnmObj(&bodyModel->mRenderObject, mBodyAnimationObjects[mCurrentAnimationIndex]);
        NNS_G3dAnmObjInit(mBodyAnimationObjects[mCurrentAnimationIndex], mBodyAnimation, modelRes, NULL);
        NNS_G3dRenderObjAddAnmObj(&bodyModel->mRenderObject, mBodyAnimationObjects[mCurrentAnimationIndex]);
        mBodyFrameCounter.ResetFrameCounter(mBodyAnimation->mFrameCount, counterFlags, speed, startFrame);
        if (blendFrames <= 0) {
            mBlendRatio = 0x1000;
            NNS_G3dRenderObjRemoveAnmObj(&bodyModel->mRenderObject, mBodyAnimationObjects[previousIndex]);
        } else {
            mBlendRatioPerCall = FX_Div(0x1000, (blendFrames + 1) << 12);
        }
    }
    if (mIsOverlayOn != 0) {
        animationObject = mBodyAnimationObjects[mCurrentAnimationIndex];
        for (i = mOverlayFirstMapIndex; i < animationObject->mNumMapData; i++) {
            animationObject->mMapData[i] &= ~0x100;
        }
    }
}

void CharacterModel::MoveAnimationObjects(s32 sourceIndex, s32 targetIndex) {
    NNSG3dRenderObj *sourceRenderObject;
    NNSG3dRenderObj *destRenderObject;

    if (sourceIndex == targetIndex) {
        return;
    }
    sourceRenderObject = &mModelSets[sourceIndex].mBodyModel->mRenderObject;
    destRenderObject = &mModelSets[targetIndex].mBodyModel->mRenderObject;
    destRenderObject->mAnmMat = sourceRenderObject->mAnmMat;
    sourceRenderObject->mAnmMat = NULL;
    destRenderObject->mAnmJnt = sourceRenderObject->mAnmJnt;
    sourceRenderObject->mAnmJnt = NULL;
    destRenderObject->mAnmVis = sourceRenderObject->mAnmVis;
    sourceRenderObject->mAnmVis = NULL;
}

void CharacterModel::StartPartAnimation(AnimationResource *animation, u32 counterFlags, s32 speed, u16 startFrame) {
    ModelRender *partModel;
    NNSG3dResMdl *modelRes;
    NNSG3dResTex *textureRes;

    if (mPartAnimation != animation) {
        if (mPartIndex >= 2) {
            return;
        }
        partModel = mModelSets[mBodyIndex].mPartModels[mPartIndex];
        modelRes = partModel->mModelResource;
        textureRes = partModel->mTextureResource;
        mPartAnimation = animation;
        NNS_G3dAnmObjInit(mPartAnimationObject, mPartAnimation, modelRes, textureRes);
        mPartFrameCounter.ResetFrameCounter(mPartAnimation->mFrameCount, counterFlags, speed, startFrame);
    } else {
        mPartFrameCounter.mFramePosition = startFrame << 12;
    }
}

void CharacterModel::UpdateAnimations() {
    mPartFrameCounter.AdvanceFrame();
    mBodyFrameCounter.AdvanceFrame();
    if (mBlendRatio >= 0x1000) {
        return;
    }
    mBlendRatio = mBlendRatio + mBlendRatioPerCall;
    if (mBlendRatio < 0x1000) {
        return;
    }
    mBlendRatio = 0x1000;
    NNS_G3dRenderObjRemoveAnmObj(&mModelSets[mBodyIndex].mBodyModel->mRenderObject,
                                 mBodyAnimationObjects[mCurrentAnimationIndex ^ 1]);
}

BOOL CharacterModel::IsAnimationAtEnd() {
    return mBodyFrameCounter.IsAtEnd();
}

void CharacterModel::SetAnimationFrameIndex(s32 frameIndex) {
    mBodyFrameCounter.mFramePosition = frameIndex << 12;
}

u16 CharacterModel::GetAnimationFrameIndex() {
    return mBodyFrameCounter.mFramePosition >> 12;
}

s32 CharacterModel::GetAnimationFrameIndexFixed() {
    return mBodyFrameCounter.mFramePosition;
}

u32 CharacterModel::GetAnimationFrameCount() {
    return mBodyFrameCounter.GetFrameCount();
}

void CharacterModel::SetAnimationSpeed(s32 speed) {
    mBodyFrameCounter.mSpeedPerCall = speed;
}

s32 CharacterModel::GetAnimationSpeed() {
    return mBodyFrameCounter.mSpeedPerCall;
}

BOOL CharacterModel::DoesAnimationStepPassFrame(s32 frameIndex) {
    return mBodyFrameCounter.DoesStepPassFrame(frameIndex);
}

void CharacterModel::StartOverlayAnimation(AnimationResource *animation, u32 counterFlags, s32 speed, u16 startFrame) {
    NNSG3dResMdl *modelRes;

    if (mOverlayAnimation == animation) {
        mOverlayFrameCounter.ReplaceClampBits(counterFlags);
        mOverlayFrameCounter.mSpeedPerCall = speed;
        return;
    }
    modelRes = mModelSets[mBodyIndex].mBodyModel->mModelResource;
    NNS_G3dRenderObjRemoveAnmObj(&mModelSets[mBodyIndex].mBodyModel->mRenderObject, mOverlayAnimationObject);
    mIsOverlayOn = 0;
    mOverlayAnimation = animation;
    NNS_G3dAnmObjInit(mOverlayAnimationObject, mOverlayAnimation, modelRes, NULL);
    mOverlayFrameCounter.ResetFrameCounter(mBodyAnimation->mFrameCount, counterFlags, speed, startFrame);
}

void CharacterModel::EnableOverlayFromIndex(s32 firstMapIndex) {
    s32 j;
    s32 i;
    NNSG3dAnmObj *animationObject;

    mOverlayFirstMapIndex = firstMapIndex;
    for (i = 0; i < 2; i++) {
        animationObject = mBodyAnimationObjects[i];
        for (j = mOverlayFirstMapIndex; j < animationObject->mNumMapData; j++) {
            animationObject->mMapData[j] &= ~0x100;
        }
    }
    animationObject = mOverlayAnimationObject;
    for (j = 0; j < mOverlayFirstMapIndex; j++) {
        animationObject->mMapData[j] &= ~0x100;
    }
    if (mIsOverlayOn != 0) {
        return;
    }
    NNS_G3dRenderObjAddAnmObj(&mModelSets[mBodyIndex].mBodyModel->mRenderObject, mOverlayAnimationObject);
    mIsOverlayOn = 1;
}

// PORT: coop. The second animation moves only the bones first to last - 1, the first one all others.
void CharacterModel::EnableOverlayForBones(s32 first, s32 last) {
    EnableOverlayFromIndex(first);
    for (s32 i = 0; i < 2; i++)
        for (s32 j = last; j < mBodyAnimationObjects[i]->mNumMapData; j++) mBodyAnimationObjects[i]->mMapData[j] |= 0x100;
    for (s32 j = last; j < mOverlayAnimationObject->mNumMapData; j++) mOverlayAnimationObject->mMapData[j] &= ~0x100;
}

void CharacterModel::DisableOverlay() {
    s32 j;
    s32 i;
    NNSG3dAnmObj *animationObject;

    if (mIsOverlayOn == 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        animationObject = mBodyAnimationObjects[i];
        for (j = 0; j < animationObject->mNumMapData; j++) {
            animationObject->mMapData[j] = mSavedMapData[j];
        }
    }
    NNS_G3dRenderObjRemoveAnmObj(&mModelSets[mBodyIndex].mBodyModel->mRenderObject, mOverlayAnimationObject);
    mIsOverlayOn = 0;
}

void CharacterModel::UpdateOverlayFrame() {
    mOverlayFrameCounter.AdvanceFrame();
    mOverlayAnimationObject->mFrame = mOverlayFrameCounter.mFramePosition;
}

void CharacterModel::RefreshNodeMatrices() {
    ModelRender *bodyModel;

    bodyModel = mModelSets[mBodyIndex].mBodyModel;
    bodyModel->TryGetNodeMatrix(11, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x30));
    bodyModel->TryGetNodeMatrix(14, mNodeMatrices);
    bodyModel->TryGetNodeMatrix(4, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x90));
    bodyModel->TryGetNodeMatrix(7, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x60));
    bodyModel->TryGetNodeMatrix(8, (MtxFx43 *) ((u8 *) mNodeMatrices + 0xf0));
    bodyModel->TryGetNodeMatrix(15, (MtxFx43 *) ((u8 *) mNodeMatrices + 0xc0));
    bodyModel->TryGetNodeMatrix(10, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x120));
    bodyModel->TryGetNodeMatrix(13, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x150));
    bodyModel->TryGetNodeMatrix(3, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x180));
    bodyModel->TryGetNodeMatrix(6, (MtxFx43 *) ((u8 *) mNodeMatrices + 0x1b0));
}
