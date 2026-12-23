#include "ov009/load_mat_texture_params.h"
#include "types.h"
#include "linked_list_ops.h"
#include "model_material_set.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "main/file_slot_loading.h"
#include "main/frame_counter.h"
#include "main/slot_players.h"
#include "render_object_resources_5.h"
#include "model_set_and_texture_getters.h"

BOOL LoadMatTextureParams(void) {
    NNSG3dResMat *materialBlock;
    NNSG3dResMat *heldMaterialBlock;
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdlSet *reusedModelSet;
    NNSG3dResMdlSet *loopOnlyModelSet;
    NNSG3dResMdl *model;
    NNSG3dResMatData *materialEntry;
    NNSG3dResDictEntryHeader *dict;
    u32 i;
    NNSG3dResMdlSet *heldBlockModelSet;
    reusedModelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52c06dc, 1));
    model = PTR_AT(NNSG3dResMdl, reusedModelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(0, materialEntry->mTexPlttBase);
    SetMatTexImageParam(0, materialEntry->mTexImageParam);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, reusedModelSet, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(1, materialEntry->mTexPlttBase);
    SetMatTexImageParam(1, materialEntry->mTexImageParam);
    heldBlockModelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52a06d9, 1));
    model = PTR_AT(
        NNSG3dResMdl, heldBlockModelSet,
        PTR_AT(NNSG3dResDictEntryHeader, &heldBlockModelSet->mDict, heldBlockModelSet->mDict.mOfsEntry)->mUnk_04);
    heldMaterialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &heldMaterialBlock->mDict, heldMaterialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, heldMaterialBlock, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    SetMatTexPlttBase(2, materialEntry->mTexPlttBase);
    for (i = 0; i < heldMaterialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &heldMaterialBlock->mDict, heldMaterialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, heldMaterialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 2, materialEntry->mTexImageParam);
    }

    dict = PTR_AT(NNSG3dResDictEntryHeader, &heldBlockModelSet->mDict, heldBlockModelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, heldBlockModelSet, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    SetMatTexPlttBase(3, materialEntry->mTexPlttBase);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 4, materialEntry->mTexImageParam);
    }

    loopOnlyModelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52b06da, 1));
    model =
        PTR_AT(NNSG3dResMdl, loopOnlyModelSet,
               PTR_AT(NNSG3dResDictEntryHeader, &loopOnlyModelSet->mDict, loopOnlyModelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 6, materialEntry->mTexImageParam);
    }

    dict = PTR_AT(NNSG3dResDictEntryHeader, &loopOnlyModelSet->mDict, loopOnlyModelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, loopOnlyModelSet, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 8, materialEntry->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52806d7, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    SetMatTexPlttBase(4, materialEntry->mTexPlttBase);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 10, materialEntry->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52906d8, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 14, materialEntry->mTexImageParam);
    }

    reusedModelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52606d6, 1));
    model = PTR_AT(NNSG3dResMdl, reusedModelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(6, materialEntry->mTexPlttBase);
    SetMatTexImageParam(16, materialEntry->mTexImageParam);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, reusedModelSet, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(7, materialEntry->mTexPlttBase);
    SetMatTexImageParam(17, materialEntry->mTexImageParam);
    reusedModelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52406d3, 1));
    model = PTR_AT(NNSG3dResMdl, reusedModelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    SetMatTexPlttBase(8, materialEntry->mTexPlttBase);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 18, materialEntry->mTexImageParam);
    }

    dict = PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, reusedModelSet, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    SetMatTexPlttBase(9, materialEntry->mTexPlttBase);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 20, materialEntry->mTexImageParam);
    }

    AcquireHeapFileInActiveSlots(0xc52506d4, 1);
    model = PTR_AT(NNSG3dResMdl, reusedModelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 22, materialEntry->mTexImageParam);
    }

    dict = PTR_AT(NNSG3dResDictEntryHeader, &reusedModelSet->mDict, reusedModelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, reusedModelSet, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 24, materialEntry->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52206d1, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock, PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit)->mUnk_04);
    SetMatTexPlttBase(10, materialEntry->mTexPlttBase);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 26, materialEntry->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52306d2, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialBlock->mDict.mNumEntry; i++) {
        dict = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
        materialEntry = PTR_AT(NNSG3dResMatData, materialBlock,
                               PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mSizeUnit * i)->mUnk_04);
        SetMatTexImageParam(i + 30, materialEntry->mTexImageParam);
    }

    AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_TTL_LZ_BIN, 1);
    AcquireHeapFileInActiveSlots(0xc52706db, 1);
    AcquireHeapFileInActiveSlots(0xc52006d5, 1);
    LoadTwoMatTextureParams();
    LoadOneMatTextureParams();
    return TRUE;
}
