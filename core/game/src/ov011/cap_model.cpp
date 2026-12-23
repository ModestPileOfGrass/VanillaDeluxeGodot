#include "ov011/cap_model.h"
#include "types.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "main/file_slot_loading.h"
#include "main/model_render.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "linked_list_ops.h"

const u32 gCapModelFileIdByCharacter[2] = {0xc51c06cf, 0xc52106d0};
const CapKindRow gCapKindRows[9] = {
    {{{0x0, 0x0}, {0x0, 0x0}}, 0x40000000, 0x1000, 0x0}, {{{0x1, 0x6}, {0x8, 0xa}}, 0x40000000, 0x1000, 0x0},
    {{{0x2, 0x2}, {0x2, 0x2}}, 0x40000000, 0x1000, 0x0}, {{{0x3, 0x3}, {0x3, 0x3}}, 0x40000000, 0x1000, 0x0},
    {{{0x4, 0x5}, {0x7, 0x9}}, 0x40000000, 0x1000, 0x0}, {{{0xb, 0x10}, {0xb, 0x10}}, 0x40000000, 0x1000, 0x0},
    {{{0xd, 0xd}, {0xd, 0xd}}, 0x40000000, 0x1000, 0x0}, {{{0xe, 0xe}, {0xe, 0xe}}, 0x40000000, 0x1000, 0x0},
    {{{0xf, 0xf}, {0xf, 0xf}}, 0x40000000, 0x1000, 0x0}};
const u16 gCapPaletteOffsetByRow[4] = {0x0, 0x2, 0x0, 0x2};
u16 gMatTexPlttBase;
u32 gMatTexImageParam;

BOOL LoadOneMatTextureParams() {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMat *materialBlock;
    NNSG3dResMatData *materialEntry;

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52d06dd, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    gMatTexPlttBase = materialEntry->mTexPlttBase;
    gMatTexImageParam = materialEntry->mTexImageParam;
    return TRUE;
}

ShellModel::ShellModel() {}

ShellModel::~ShellModel() {}

BOOL ShellModel::TryInitModelRenderObject() {
    return mModel.InitModelRenderObject(FindSlotFileData(0xc52d06dd), 0, 1) != 0;
}

BOOL ShellModel::Draw(BOOL drawFlag, u32 unusedArgument, u32 diffuseColor, u32 ambientColor, BOOL drawUntexturedPass) {
    NNSG3dResMatData *material;

    if (drawFlag != 0) {
        mModel.mRenderObject.mFlag |= 4;
    } else {
        mModel.mRenderObject.mFlag &= ~4;
    }
    material = mModel.GetMatData(0);
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x40);
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x80);
    NNS_G3dMdlSetMdlDiffAll(mModel.mModelResource, diffuseColor);
    NNS_G3dMdlSetMdlAmbAll(mModel.mModelResource, *(u16 *) &ambientColor);
    if (drawUntexturedPass != 0) {
        NNS_G3dMdlSetMdlPolygonModeAll(mModel.mModelResource, 2);
        material->mTexImageParam = 0;
        mModel.DrawWithoutTransformSetup();
        NNS_G3dMdlSetMdlPolygonModeAll(mModel.mModelResource, 0);
        material->mTexImageParam = gMatTexImageParam;
    } else {
        mModel.DrawWithoutTransformSetup();
    }
    return TRUE;
}

BOOL LoadTwoMatTextureParams() {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMat *materialBlock;
    NNSG3dResMatData *materialEntry;

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc51c06cf, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    gMatTexPlttBases[0] = materialEntry->mTexPlttBase;
    gMatTexImageParams[0] = materialEntry->mTexImageParam;
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52106d0, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    gMatTexPlttBases[1] = materialEntry->mTexPlttBase;
    gMatTexImageParams[1] = materialEntry->mTexImageParam;
    AcquireHeapFileInActiveSlots(0xc51b06ce, 1);
    return TRUE;
}

CapModel::CapModel() {}

CapModel::~CapModel() {}

BOOL CapModel::TryInitModelAndAnm(u8 tableIndex) {
    mTableIndex = tableIndex;
    if (mModel.InitModelRenderObject(FindSlotFileData(gCapModelFileIdByCharacter[tableIndex]), 0, 1) == 0) {
        return FALSE;
    }
    return ((AnimationHolder *) &mAnimation)
               ->InitAnimationObject(&mModel.mRenderObject, FindSlotFileData(0xc51b06ce), 0, NULL) != 0;
}

BOOL CapModel::Draw(BOOL drawFlag, u32 frameIndexFixed, u32 paletteRow, u32 diffuseColor, u32 ambientColor,
                    BOOL drawUntexturedPass) {
    NNSG3dResMatData *material;

    switch (mKind) {
        case 0:
        case CAP_MODEL_KIND_GOAL_PUTON_CAP:
        case CAP_MODEL_KIND_KISS:
        case CAP_MODEL_KIND_SHY:
        case CAP_MODEL_KIND_ESCORT:
            mAnimation.mAnimationObject->mFrame = frameIndexFixed;
            break;
        default:
            mAnimation.mAnimationObject->mFrame = mFrameCounter.mFramePosition;
            mFrameCounter.AdvanceFrame();
            break;
    }
    if (drawFlag != 0) {
        mModel.mRenderObject.mFlag |= 4;
    } else {
        mModel.mRenderObject.mFlag &= ~4;
    }
    material = mModel.GetMatData(0);
    material->mTexPlttBase = gCapPaletteOffsetByRow[paletteRow] + gMatTexPlttBases[mTableIndex];
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x40);
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x80);
    NNS_G3dMdlSetMdlDiffAll(mModel.mModelResource, *(u16 *) &diffuseColor);
    NNS_G3dMdlSetMdlAmbAll(mModel.mModelResource, *(u16 *) &ambientColor);
    if (drawUntexturedPass != 0) {
        NNS_G3dMdlSetMdlPolygonModeAll(mModel.mModelResource, 2);
        material->mTexImageParam = 0;
        mModel.DrawWithoutTransformSetup();
        NNS_G3dMdlSetMdlPolygonModeAll(mModel.mModelResource, 0);
        material->mTexImageParam = gMatTexImageParams[mTableIndex];
    } else {
        mModel.DrawWithoutTransformSetup();
    }
    return TRUE;
}

void CapModel::StartKindAnimation(s32 kind, BOOL modelIndex, s32 unusedArgument) {
    const CapKindRow *row;

    mKind = kind;
    ((AnimationHolder *) &mAnimation)
        ->SetupAnimationAndFrame(gCapKindRows[mKind].mAnimationIndices[mTableIndex][modelIndex == 1], 0);
    row = &gCapKindRows[mKind];
    mFrameCounter.ResetFrameCounter(mFrameCount, row->mCounterFlags, row->mSpeedPerCall, row->mStartFrame);
}
