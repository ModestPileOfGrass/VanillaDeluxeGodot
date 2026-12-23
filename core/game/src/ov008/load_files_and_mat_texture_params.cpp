#include "ov008/load_files_and_mat_texture_params.h"
#include "types.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "main/file_slot_loading.h"
#include "main/frame_counter.h"
#include "main/slot_players.h"
#include "render_object_resources_5.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "linked_list_ops.h"

s32 LoadFilesAndSetMatTexParams(void) {
    NNSG3dResMat *materialTable = NULL;
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMatData *material;
    NNSG3dResMat *materialTableCopy;
    u32 i;
    NNSG3dResDictEntryHeader *entryHeader;
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52c06dc, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    material = PTR_AT(NNSG3dResMatData, materialTable,
                      PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(0, material->mTexPlttBase);
    SetMatTexImageParam(0, material->mTexImageParam);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    material = PTR_AT(NNSG3dResMatData, materialTable,
                      PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(1, material->mTexPlttBase);
    SetMatTexImageParam(1, material->mTexImageParam);
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52a06d9, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTableCopy = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialTable = materialTableCopy;
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
    material = PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    SetMatTexPlttBase(2, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 2, material->mTexImageParam);
    }

    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
    material = PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    SetMatTexPlttBase(3, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 4, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52b06da, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTableCopy = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialTableCopy->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTableCopy->mDict, materialTableCopy->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTableCopy, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 6, material->mTexImageParam);
    }
    materialTable = materialTableCopy;

    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 8, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52806d7, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
    material = PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    SetMatTexPlttBase(4, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 10, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52906d8, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 14, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52606d6, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    material = PTR_AT(NNSG3dResMatData, materialTable,
                      PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(6, material->mTexPlttBase);
    SetMatTexImageParam(16, material->mTexImageParam);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    material = PTR_AT(NNSG3dResMatData, materialTable,
                      PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry)->mUnk_04);
    SetMatTexPlttBase(7, material->mTexPlttBase);
    SetMatTexImageParam(17, material->mTexImageParam);
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52406d3, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
    material = PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    SetMatTexPlttBase(8, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 18, material->mTexImageParam);
    }

    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
    material = PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    SetMatTexPlttBase(9, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 20, material->mTexImageParam);
    }

    AcquireHeapFileInActiveSlots(0xc52506d4, 1);
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 22, material->mTexImageParam);
    }

    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
    model = PTR_AT(NNSG3dResMdl, modelSet, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 24, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52206d1, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
    material = PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * 1));
    SetMatTexPlttBase(10, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 26, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52306d2, 1));
    model = PTR_AT(NNSG3dResMdl, modelSet,
                   PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry)->mUnk_04);
    materialTable = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialTable->mDict, materialTable->mDict.mOfsEntry);
        material =
            PTR_AT(NNSG3dResMatData, materialTable, *PTR_AT(u32, entryHeader->mData, entryHeader->mSizeUnit * i));
        SetMatTexImageParam(i + 30, material->mTexImageParam);
    }

    AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_MAP_LZ_BIN, 1);
    AcquireHeapFileInActiveSlots(0xc52706db, 1);
    AcquireHeapFileInActiveSlots(0xc52006d5, 1);
    LoadTwoMatTextureParams();
    LoadOneMatTextureParams();
    return 1;
}
