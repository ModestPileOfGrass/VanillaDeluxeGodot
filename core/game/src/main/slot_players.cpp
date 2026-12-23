#include "coop.h"  // PORT: coop
#include "main/slot_players.h"
#include "main/frame_counter.h"
#include "ov010/slot_player.h"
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
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/remembered_game_state.h"
#include "main/course_table.h"
#include "ov000/course_scene.h"
#include "sequence_archive_slot_control.h"

const u16 gSlotPlayerObjectIds[2] = {0x15, 0x15};

static inline NNSG3dResMat *GetMaterialTable(NNSG3dResMdl *model);

static inline NNSG3dResMatData *GetMaterialByIndex(NNSG3dResMat *materialTable, u32 index);

static inline NNSG3dResMdl *GetModelByIndex(NNSG3dResMdlSet *modelSet, u32 index);

void ResumeAndStartSeqAtNormalTempo(s32 sequenceId) {
    ResumeCurrentSeqAndStopSecondSeq(0, 30);
    StartSeqUnlessCurrent(sequenceId, 0);
    SetSeqTempoRatio(0x100);
}

s32 LoadMarioMatTextureParams(void) {
    NNSG3dResMat *materialTable = NULL;
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMatData *material;
    NNSG3dResMatData *materialData;
    NNSG3dResMat *materialBlock;
    u32 i;
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52c06dc, 1));
    model = GetModelByIndex(modelSet, 0);
    materialTable = GetMaterialTable(model);
    material = GetMaterialByIndex(materialTable, 0);
    SetMatTexPlttBase(0, material->mTexPlttBase);
    SetMatTexImageParam(0, material->mTexImageParam);
    model = GetModelByIndex(modelSet, 1);
    materialTable = GetMaterialTable(model);
    material = GetMaterialByIndex(materialTable, 0);
    SetMatTexPlttBase(1, material->mTexPlttBase);
    SetMatTexImageParam(1, material->mTexImageParam);
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52a06d9, 1));
    model = GetModelByIndex(modelSet, 0);
    materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    materialTable = materialBlock;
    material = GetMaterialByIndex(materialTable, 1);
    SetMatTexPlttBase(2, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        material = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 2, material->mTexImageParam);
    }

    model = GetModelByIndex(modelSet, 1);
    materialTable = GetMaterialTable(model);
    material = GetMaterialByIndex(materialTable, 1);
    SetMatTexPlttBase(3, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        material = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 4, material->mTexImageParam);
    }

    model = GetModelByIndex(
        (modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52b06da, 1))), 0);
    materialTable = GetMaterialTable(model);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        materialData = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 6, materialData->mTexImageParam);
    }

    model = GetModelByIndex(modelSet, 1);
    materialTable = GetMaterialTable(model);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        material = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 8, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52806d7, 1));
    model = GetModelByIndex(modelSet, 0);
    materialTable = GetMaterialTable(model);
    material = GetMaterialByIndex(materialTable, 1);
    SetMatTexPlttBase(4, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        material = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 10, material->mTexImageParam);
    }

    model = GetModelByIndex(modelSet, 1);
    materialTable = GetMaterialTable(model);
    material = GetMaterialByIndex(materialTable, 1);
    SetMatTexPlttBase(5, material->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        material = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 12, material->mTexImageParam);
    }

    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52906d8, 1));
    model = GetModelByIndex(modelSet, 0);
    materialTable = GetMaterialTable(model);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        material = GetMaterialByIndex(materialTable, i);
        SetMatTexImageParam(i + 14, material->mTexImageParam);
    }

    return 1;
}

s32 LoadLuigiMatTextureParams(void) {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMat *materialTable;
    u32 i;
    NNSG3dResMatData *material;
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52606d6, 1));
    material = GetMaterialByIndex(GetMaterialTable(GetModelByIndex(modelSet, 0)), 0);
    SetMatTexPlttBase(6, material->mTexPlttBase);
    SetMatTexImageParam(16, material->mTexImageParam);
    material = GetMaterialByIndex(GetMaterialTable(GetModelByIndex(modelSet, 1)), 0);
    SetMatTexPlttBase(7, material->mTexPlttBase);
    SetMatTexImageParam(17, material->mTexImageParam);
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52406d3, 1));
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 0));
    SetMatTexPlttBase(8, GetMaterialByIndex(materialTable, 1)->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 18, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 1));
    SetMatTexPlttBase(9, GetMaterialByIndex(materialTable, 1)->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 20, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    AcquireHeapFileInActiveSlots(0xc52506d4, 1);
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 0));
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 22, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 1));
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 24, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52206d1, 1));
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 0));
    SetMatTexPlttBase(10, GetMaterialByIndex(materialTable, 1)->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 26, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 1));
    SetMatTexPlttBase(11, GetMaterialByIndex(materialTable, 1)->mTexPlttBase);
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 28, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) AcquireHeapFileInActiveSlots(0xc52306d2, 1));
    materialTable = GetMaterialTable(GetModelByIndex(modelSet, 0));
    for (i = 0; i < materialTable->mDict.mNumEntry; i++) {
        SetMatTexImageParam(i + 30, GetMaterialByIndex(materialTable, i)->mTexImageParam);
    }
    return 1;
}

s32 LoadSlotPlayerFiles(void) {
    s32 isLinkSession;
    AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_LZ_BIN, 1);
    AcquireHeapFileInActiveSlots(FILE_PLAYER_PL2_LZ_BIN, 1);
    isLinkSession = gLinkSessionKind != 0;
    if (!isLinkSession) {
        AcquireHeapFileInActiveSlots(FILE_PLAYER_PLNOVS_LZ_BIN, 1);
    }
    AcquireHeapFileInActiveSlots(0xc52706db, 1);
    AcquireHeapFileInActiveSlots(0xc52006d5, 1);
    if (GetSlotCount() == 1) {
        if (GetSlotCharacter(0) == 1) {
            AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_LUIGI_LZ_BIN, 1);
            LoadLuigiMatTextureParams();
        } else {
            AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_MARIO_LZ_BIN, 1);
            LoadMarioMatTextureParams();
        }
    } else {
        AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_LUIGI_LZ_BIN, 1);
        AcquireHeapFileInActiveSlots(FILE_PLAYER_PL_MARIO_LZ_BIN, 1);
        LoadMarioMatTextureParams();
        LoadLuigiMatTextureParams();
    }
    LoadTwoMatTextureParams();
    LoadOneMatTextureParams();
    return 1;
}

void ResetAllSlots(void) {
    s32 i;
    s32 j;
    for (i = 0; i < 2; i++) {
        s32 isLinkSession;
        gObjectBySlot[i] = NULL;
        gLivesRemaining[i] = 5;
        gCoinCounts[i] = 0;
        gScores[i] = 0;
        isLinkSession = gLinkSessionKind != 0;
        if (!isLinkSession) {
            gSlotStoredPowers[i] = 1;
        } else {
            gSlotStoredPowers[i] = 0;
        }
        SetSlotPower(i, 0);
        for (j = 0; j < 4; j++) {
            gJumpPressedHistory[i][j] = 0;
            gJumpDownHistory[i][j] = 0;
        }
    }
}

void SlotPlayer::SetSlotObject(s32 slotIndex) {
    gObjectBySlot[slotIndex] = this;
}

SlotPlayer *GetObjectBySlot(u32 slot) {
    return gObjectBySlot[slot];
}

SlotPlayer *GetCurrentSlotObject(void) {
    return gObjectBySlot[gCurrentSlot];
}

void CreateSlotObject(u32 slotIndex, u32 character, u32 paramUpperBits, Vector *position, Rotation *rotation) {
    gObjectBySlot[slotIndex] = (SlotPlayer *) CreateWithStartValues(
        gSlotPlayerObjectIds[character], (slotIndex & 15) + ((paramUpperBits & ~0xff) + ((character & 15) << 4)),
        position, rotation, NULL, NULL);
}

void SetLivesRemaining(s32 slotIndex, s32 lives) {
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    gLivesRemaining[slotIndex] = lives;
}

s32 GetSlotLivesRemaining(s32 slotIndex) {
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    return gLivesRemaining[slotIndex];
}

static inline u32 *GetDictEntryOffsetPointer(NNSG3dResDict *dictionary, u32 index) {
    NNSG3dResDictEntryHeader *entryHeader = PTR_AT(NNSG3dResDictEntryHeader, dictionary, dictionary->mOfsEntry);
    return &PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * index)->mUnk_04;
}

static inline NNSG3dResMdl *GetModelByIndex(NNSG3dResMdlSet *modelSet, u32 index) {
    return PTR_AT(NNSG3dResMdl, modelSet, *GetDictEntryOffsetPointer(&modelSet->mDict, index));
}

static inline NNSG3dResMat *GetMaterialTable(NNSG3dResMdl *model) {
    return PTR_AT(NNSG3dResMat, model, model->mOfsMat);
}

static inline NNSG3dResMatData *GetMaterialByIndex(NNSG3dResMat *materialTable, u32 index) {
    return PTR_AT(NNSG3dResMatData, materialTable, *GetDictEntryOffsetPointer(&materialTable->mDict, index));
}

void AddLifeToSlot(u32 slotIndex) {
    if (slotIndex & ~1) {
        return;
    }
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    if (gLivesRemaining[slotIndex] < 99) {
        gLivesRemaining[slotIndex] += 1;
    }
}

s32 RemoveLifeFromSlot(u32 slotIndex) {
    s32 isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        if (gLivesLevel == 2) {
            return gLivesRemaining[slotIndex];
        }
    }
    if ((slotIndex & ~1) == 0) {
        slotIndex = coop_purse(slotIndex);  // PORT: coop
        if (coop_campaign() && gLivesRemaining[slotIndex] <= 0) return 0;
        gLivesRemaining[slotIndex] -= 1;
        return gLivesRemaining[slotIndex];
    }
    return 0;
}

void SetLifeRemovalCount(s32 slotIndex, s32 count) {
    gLifeRemovalCounts[slotIndex] = count;
}

u32 GetLifeRemovalCount(s32 slotIndex) {
    return gLifeRemovalCounts[slotIndex];
}

// Raises the slot's removal count only while the time left, rounded up to whole seconds, is not 0.
void AddLifeRemovalIfTimeRemaining(s32 slotIndex) {
    if (((gTimeRemaining + 0xfff) >> 12) != 0) {
        gLifeRemovalCounts[slotIndex]++;
    }
}

void SetCollectedCoinCount(u32 slotIndex, u32 value) {
    gCollectedCoinCounts[slotIndex] = value;
}

u32 GetCollectedCoinCount(s32 slotIndex) {
    return gCollectedCoinCounts[slotIndex];
}

void AddCollectedCoin(s32 slotIndex) {
    gCollectedCoinCounts[slotIndex]++;
}

void SetStarCoinCount(u32 slotIndex, u32 value) {
    gStarCoinCounts[slotIndex] = value;
}

void AddStarCoin(s32 slotIndex) {
    gStarCoinCounts[slotIndex]++;
}

void SetCoinCount(s32 slotIndex, u32 coins) {
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    gCoinCounts[slotIndex] = coins;
}

u32 GetCoinCount(s32 slotIndex) {
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    return gCoinCounts[slotIndex];
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

BOOL TryAddCoin(s32 slotIndex) {
    if (slotIndex < 0 || slotIndex >= 2) {
        return FALSE;
    }
    if (IsLinkSessionActive()) {
        if (gCoinCounts[slotIndex] != 7) {
            gCoinCounts[slotIndex]++;
        } else {
            CreatePickedProcessByCoinsAndSound(slotIndex);
            gCoinCounts[slotIndex] = 0;
        }
    } else {
        if (gCoinCounts[coop_purse(slotIndex)] != 99) {  // PORT: coop
            gCoinCounts[coop_purse(slotIndex)]++;
        } else {
            AddScoreAboveSlotPlayer(8, slotIndex);
            gCoinCounts[coop_purse(slotIndex)] = 0;
        }
    }
    return TRUE;
}

void SetScore(s32 slotIndex, u32 score) {
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    gScores[slotIndex] = score;
}

u32 GetScore(s32 slotIndex) {
    slotIndex = coop_purse(slotIndex);  // PORT: coop
    return gScores[slotIndex];
}

void AddScore(u32 slotIndex, s32 amount) {
    if (slotIndex & ~1) {
        return;
    }
    gScores[coop_purse(slotIndex)] += amount;  // PORT: coop
    gSaveCache.mRunningScore += amount;
}

void SetClaimedCountPositions(s32 slotIndex, s32 value) {
    gClaimedCountPositions[slotIndex] = value;
}

s32 GetClaimedCountPositions(s32 slotIndex) {
    return gClaimedCountPositions[slotIndex];
}

void SetReachedCountPositions(s32 slotIndex, s32 value) {
    gReachedCountPositions[slotIndex] = value;
}

s32 GetReachedCountPositions(s32 slotIndex) {
    return gReachedCountPositions[slotIndex];
}

void SetSlotCount(u32 count) {
    gSlotCount = count;
}

s32 GetSlotCount(void) {
    return gSlotCount;
}

void SetSlotMask(u32 value) {
    gSlotMask = value;
}

s32 GetSlotMask(void) {
    return gSlotMask;
}

void SetSlotCharacter(s32 slotIndex, u32 character) {
    gSlotCharacters[slotIndex] = character;
}

u32 GetSlotCharacter(s32 slotIndex) {
    return gSlotCharacters[slotIndex];
}

void SetSlotStoredPower(s32 slotIndex, u32 storedPower) {
    gSlotStoredPowers[slotIndex] = storedPower;
}

u32 GetSlotStoredPower(s32 slotIndex) {
    return gSlotStoredPowers[slotIndex];
}

void SetDeathStarted(s32 slotIndex, u32 value) {
    gHasDeathStarted[slotIndex] = value;
}

u32 IsDeathStarted(s32 slotIndex) {
    return gHasDeathStarted[slotIndex];
}

void SetMatTexPlttBase(s32 index, u32 plttBase) {
    gMatTexPlttBaseTable[index] = plttBase;
}

u32 GetMatTexPlttBase(s32 index) {
    return gMatTexPlttBaseTable[index];
}

void SetMatTexImageParam(s32 index, s32 imageParam) {
    gMatTexImageParamTable[index] = imageParam;
}

s32 GetMatTexImageParam(s32 index) {
    return gMatTexImageParamTable[index];
}

void SetSlotPower(s32 slotIndex, s8 value) {
    gSlotPowers[slotIndex] = value;
}

s32 GetSlotPower(s32 slotIndex) {
    return gSlotPowers[slotIndex];
}

void RefreshViewCenterAndVelocityBySlot(u32 slotIndex) {
    RefreshSlotViewCenterAndVelocity(GetObjectBySlot(slotIndex), slotIndex);
    coop_view_center(slotIndex);  // PORT: coop
}

void SetInvincibleTimer(s8 slotIndex, u32 value) {
    gInvincibleTimers[slotIndex] = value;
}

s32 GetInvincibleTimer(s8 slotIndex) {
    return gInvincibleTimers[slotIndex];
}

void SetSlotUnreadValue(s8 index, u32 value) {
    gUnreadSlotValues[index] = value;
}

void SetColorTimer(s32 slotIndex, s32 value) {
    gColorTimers[slotIndex] = value;
}

s32 GetColorTimer(s8 slotIndex) {
    return gColorTimers[slotIndex];
}

void SetGaugeValue(s32 slotIndex, s32 value) {
    gGaugeValues[slotIndex] = value;
}

s32 GetGaugeValue(s32 slotIndex) {
    return gGaugeValues[slotIndex];
}

// Adds to the slot's gauge value, limits the value to 1000 and returns it.
s32 AddGaugeValueClamped(s32 slotIndex, s32 amount) {
    s16 *entryPtr;

    entryPtr = &gGaugeValues[slotIndex];
    *entryPtr += amount;
    if (*entryPtr > 1000) {
        *entryPtr = 1000;
    }
    return *entryPtr;
}

void SetSlotSignal(s32 slotIndex, s32 signal) {
    gSlotSignals[slotIndex] = signal;
}

s32 GetSlotSignal(s32 slotIndex) {
    return gSlotSignals[slotIndex];
}

void SetMoveTargetPos(s32 targetX, s32 targetY, s32 targetZ) {
    gMoveTargetPos[0] = targetX;
    gMoveTargetPos[1] = targetY;
    gMoveTargetPos[2] = targetZ;
}

void SetMoveTargetPosFromVector(Vector *position) {
    SetMoveTargetPos(position->x, position->y, position->z);
}

void SetAimPos(s32 aimX, s32 aimY, s32 aimZ) {
    gAimPos[0] = aimX;
    gAimPos[1] = aimY;
    gAimPos[2] = aimZ;
}

void SetAimPosFromVector(Vector *position) {
    SetAimPos(position->x, position->y, position->z);
}

BOOL IsAimRequested(void) {
    return gIsAimRequested;
}

void SetAimRequested(s32 value) {
    gIsAimRequested = value;
}

BOOL IsSurpriseRequested(void) {
    return gIsSurpriseRequested;
}

void SetSurpriseRequested(s32 value) {
    gIsSurpriseRequested = value;
}

ExecuteGatedObject::ExecuteGatedObject() {
    mGroup = 3;
    mGroupMask = (1 << mGroup) | 0x80;
    mGroupMask |= 0x40;
}

BOOL ExecuteGatedObject::TryPassExecuteGate() {
    if (!WorldObject::TryPassExecuteGate() || gUnwrittenExecuteGateFlag != 0 && mIgnoresExecuteGateFlag == 0) {
        return FALSE;
    }
    return TRUE;
}

void WorldObject::AddPosX(s32 amount) {
    mPos.x += amount;
}

void WorldObject::SetPosX(s32 posX) {
    mPos.x = posX;
}
