#include "main/textured_strip.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov000/tile_contact.h"
#include "types.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/rect_records.h"
#include "main/emitter_managers.h"
#include "particle_system.h"
#include "ov000/reactive_object.h"
#include "parent_start_and_heap_forwarding.h"
#include "heap_block_free_and_resize.h"
#include "main/file_ids.h"

u32 AllocPaletteVramOffset(u32 size, u32 fromStart);  // PORT: ov127, see InitEmitterManagers

const u32 gFirstResourceFileIds[3] = {FILE_PARTICLE_SPL_SPA, FILE_PARTICLE_SPL_COURSESEL_SPA,
                                      FILE_PARTICLE_SPL_DEMO_SPA};
const SecondResourceRow gSecondResourceRows[9] = {{0x6c2, 0x13}, {0x6c3, 0x2a}, {0x6c4, 0x40},
                                                  {0x6c5, 0x56}, {0x6c6, 0x69}, {0x6c7, 0x7f},
                                                  {0x6c8, 0x96}, {0x6c9, 0xac}, {0x6ca, 0xaf}};

u8 gEmitterAdvanceAllowed = 1;

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

BOOL IsKindNumberInOv128Range(u32 kindNumber) {
    if (kindNumber >= 0x154 && kindNumber <= 0x165) {
        return TRUE;
    }
    return FALSE;
}

BOOL IsKindNumberWithoutOverlay(u32 kindNumber) {
    if (kindNumber >= 0x166 && kindNumber <= 0x180) {
        return TRUE;
    }
    return FALSE;
}

void SetMgvsEmitterResourceFile(LoadedFile *loadedFile) {
    gMgvsEmitterResourceFile = loadedFile;
}

LoadedFile *GetMgvsEmitterResourceFile(void) {
    return gMgvsEmitterResourceFile;
}

void SetEmitterResourceFile(LoadedFile *loadedFile) {
    gEmitterResourceFile = loadedFile;
}

LoadedFile *GetEmitterResourceFile(void) {
    return gEmitterResourceFile;
}

s32 AllocTextureOffsetFromEndCallback(s32 size) {
    u32 offset;
    AllocTextureOffsetFromEnd(&offset, size);
    return offset;
}

void RefreshRectIdAtWrapper(ReactiveObject *reactiveObject, Vector *position) {
    reactiveObject->RefreshRectIdAt(position);
}

EmitterManagerHolder::EmitterManagerHolder() {
    gEmitterManagers = this;
    mFirstEmitterManager = NULL;
    mSecondEmitterManager = NULL;
    mEmitter227Slot.mHandle = 0;
    mEmitOnStartHandle = 0;
    mEmitter213Slot.mHandle = 0;
    mEmitter212Slot.mHandle = 0;
    mEmitter113Slot.mHandle = 0;
    mEmitter114Slot.mHandle = 0;
    mEmitter111Slot.mHandle = 0;
    mEmitter112Slot.mHandle = 0;
    mEmitter235Slot.mHandle = 0;
    mEmitter207Slot.mHandle = 0;
    mUnk_7dc.mHandle = 0;
}

EmitterManagerHolder::~EmitterManagerHolder() {
    if (gEmitterPool != NULL) {
        RemoveAllEmitterEntries(&mEntryTable);
        ForwardFreeToCurrentHeap(gEmitterPool);
        gEmitterPool = NULL;
    }
    mFirstEmitterManager = NULL;
    mSecondEmitterManager = NULL;
    gEmitterManagers = NULL;
}

u32 AllocEmitterPoolBytes(s32 byteCount) {
    u32 oldCursor = gEmitterPoolCursor;
    gEmitterPoolCursor = oldCursor + byteCount;
    return oldCursor;
}

void EmitterManagerHolder::InitEmitterManagers(s32 resourceFileIndex) {
    u32 poolSize;
    u32 *poolBase;
    s32 hasLinkSessionKind;

    if (GetMainFunctionIndex() == 0) {
        gFirstMaxEmitters = 30;
        gFirstMaxParticles = 100;
        gEmitterEntryCount = 30;
        poolSize = 0x8c00;
        if ((gCourseSetupFlags & 0x40) != 0 && FindSecondResourceRow(gCurrentFlatItemIndex) != NULL) {
            gSecondMaxEmitters = 30;
            gSecondMaxParticles = 200;
            gEmitterEntryCount += 30;
            poolSize += 0x5000;
        } else if (resourceFileIndex == 1) {
            gFirstMaxParticles = 150;
        }
    } else {
        gFirstMaxEmitters = 40;
        gFirstMaxParticles = 256;
        gEmitterEntryCount = 40;
        poolSize = 0x8c00;
    }
    poolBase = (u32 *) AllocBufferFromCurrentHeap(poolSize);
    gEmitterPool = poolBase;
    gEmitterPoolCursor = (u32) poolBase;
    gEmitterPoolEnd = (u32) poolBase + poolSize;
    mFirstEmitterManager =
        SPLManager_Create((void *(*) (u32)) AllocEmitterPoolBytes, gFirstMaxEmitters, gFirstMaxParticles, 15, 16, 62);
    if (GetMainFunctionIndex() == 0) {
        mFirstEmitterManager->mMiscPolygonAttr = 0;
        hasLinkSessionKind = 0;
        if (gLinkSessionKind != 0) {
            hasLinkSessionKind = 1;
        }
        if (hasLinkSessionKind != 0) {
            mFirstResourceFile = GetEmitterResourceFile();
        } else {
            mFirstResourceFile = AcquireHeapFileInActiveSlots(gFirstResourceFileIds[resourceFileIndex], 0);
        }
    } else {
        mFirstEmitterManager->mMiscPolygonAttr = 0x8000;
        mFirstResourceFile = GetMgvsEmitterResourceFile();
    }
    SPLManager_LoadResources(mFirstEmitterManager, (struct ParticleFileHeader *) mFirstResourceFile);
    if (GetMainFunctionIndex() == 0) {
        SPLManager_UploadTextures(mFirstEmitterManager);
        SPLManager_UploadPalettes(mFirstEmitterManager);
    } else {
        SPLManager_UploadTexturesEx(mFirstEmitterManager, (s32(*)(s32, s32)) AllocTextureOffsetFromEndCallback);
        // PORT: the original calls through RefreshRectIdAtWrapper to a fixed address. In the minigames another overlay
        // lies there, and with it this function.
        SPLManager_UploadPalettesEx(mFirstEmitterManager, (s32(*)(s32, s32)) AllocPaletteVramOffset);
    }
    if (GetMainFunctionIndex() == 0 && !IsLinkSessionActive()) {
        u32 currentHeap = (u32) gCurrentHeap;
        s32 blockSize = mFirstResourceFile->mBlockSize;
        GetHeapBlockSizeWrapper((Heap *) currentHeap, mFirstResourceFile);  // PORT: the block was only in the register
        ResizeHeapBlock((struct Heap *) currentHeap, (s32) mFirstResourceFile, blockSize);
    }
    if (GetMainFunctionIndex() == 0 && (gCourseSetupFlags & 0x40) != 0 &&
        FindSecondResourceRow(gCurrentFlatItemIndex) != NULL) {
        InitSecondEmitterManager();
    }
    gActiveEmitterManager = mFirstEmitterManager;
    gEmitterAdvanceAllowed = 1;
}

// Returns the row whose flat item index equals the argument, or NULL when no row has it.
const SecondResourceRow *FindSecondResourceRow(s32 flatIndex) {
    const SecondResourceRow *result = NULL;
    const SecondResourceRow *currentRow = gSecondResourceRows;
    s32 i;

    for (i = 0; i < 9; i++, currentRow++) {
        if (currentRow->mFlatItemIndex == flatIndex) {
            result = currentRow;
            break;
        }
    }
    return result;
}

// Returns the file id of the row for the current flat item index, or 0x6c3 when there is none.
u32 LookupSecondResourceFileId(void) {
    const SecondResourceRow *row = FindSecondResourceRow(gCurrentFlatItemIndex);
    if (row != NULL) {
        return row->mFileId;
    }
    return 0x6c3;
}

void EmitterManagerHolder::InitSecondEmitterManager() {
    u32 currentHeap;
    s32 blockSize;

    mSecondEmitterManager =
        SPLManager_Create((void *(*) (u32)) AllocEmitterPoolBytes, gSecondMaxEmitters, gSecondMaxParticles, 15, 16, 62);
    mSecondEmitterManager->mMiscPolygonAttr = 0;
    mSecondResourceFile = AcquireHeapFileInActiveSlots(LookupSecondResourceFileId(), 0);
    SPLManager_LoadResources(mSecondEmitterManager, (struct ParticleFileHeader *) mSecondResourceFile);
    SPLManager_UploadTextures(mSecondEmitterManager);
    SPLManager_UploadPalettes(mSecondEmitterManager);
    blockSize = mSecondResourceFile->mBlockSize;
    currentHeap = (u32) gCurrentHeap;
    GetHeapBlockSizeWrapper((Heap *) currentHeap, mSecondResourceFile);  // PORT: the block was only in the register
    ResizeHeapBlock((struct Heap *) currentHeap, (s32) mSecondResourceFile, blockSize);
}

void EmitterManagerHolder::AdvanceEmitterManagers() {
    if (gEmitterAdvanceAllowed != 0 || (GetMainFunctionIndex() == 0 && IsLinkSessionActive())) {
        RemoveDiscardedEmitterEntries(&mEntryTable);
        SPLManager_Update(mFirstEmitterManager);
        if (mSecondEmitterManager != NULL) {
            SPLManager_Update(mSecondEmitterManager);
        }
    }
    gEmitterAdvanceAllowed = 1;
}

void DrawEmitterManagers(void) {
    if (gEmitterManagers == NULL) {
        return;
    }
    SPLManager_Draw(gEmitterManagers->mFirstEmitterManager, &gViewMatrix);
    if (gEmitterManagers->mSecondEmitterManager == NULL) {
        return;
    }
    SPLManager_Draw(gEmitterManagers->mSecondEmitterManager, &gViewMatrix);
}

ParticleEmitter *CreateEmitterAt(u32 resourceId, Vector *position) {
    Vector wrappedPosition;

    wrappedPosition.x = position->x;
    wrappedPosition.y = position->y;
    wrappedPosition.z = position->z;
    if (GetMainFunctionIndex() == 0) {
        gWrapPositionFunc(&wrappedPosition, 1);
    }
    return SPLManager_CreateEmitter(gEmitterManagers->mFirstEmitterManager, resourceId, &wrappedPosition);
}

ParticleEmitter *CreateEmitterAtWithOptionalCallback(u32 resourceId, Vector *position, void *callbackData,
                                                     ParticleEmitterStoreFn storeFn) {
    Vector wrappedPosition;

    wrappedPosition.x = position->x;
    wrappedPosition.y = position->y;
    wrappedPosition.z = position->z;
    if (GetMainFunctionIndex() == 0) {
        gWrapPositionFunc(&wrappedPosition, 1);
    }
    if (callbackData != NULL) {
        return SPLManager_CreateEmitterWithCallback(gActiveEmitterManager, resourceId, &wrappedPosition, callbackData,
                                                    storeFn);
    }
    return SPLManager_CreateEmitter(gActiveEmitterManager, resourceId, &wrappedPosition);
}

void StoreEmitterThreeHalfwords(ParticleEmitter *particleEmitter, void *sourceHalfwords) {
    particleEmitter->mAxis.x = ((s16 *) sourceHalfwords)[0];
    particleEmitter->mAxis.y = ((s16 *) sourceHalfwords)[1];
    particleEmitter->mAxis.z = ((s16 *) sourceHalfwords)[2];
}

ParticleEmitter *CreateEmitterAtWithThreeHalfwords(u32 resourceId, Vector *position, void *callbackData) {
    return CreateEmitterAtWithOptionalCallback(resourceId, position, callbackData, StoreEmitterThreeHalfwords);
}

void StoreEmitterWordForSecondManager(ParticleEmitter *particleEmitter, void *sourceWord) {
    particleEmitter->mPlaneYOverride = *(s32 *) sourceWord;
}

void StoreEmitterWord(ParticleEmitter *particleEmitter, void *sourceWord) {
    particleEmitter->mEmitRadius = *(s32 *) sourceWord;
}

ParticleEmitter *CreateEmitterAtWithWord(u32 resourceId, Vector *position, void *callbackData) {
    return CreateEmitterAtWithOptionalCallback(resourceId, position, callbackData, StoreEmitterWord);
}

void StoreEmitterHalfword(ParticleEmitter *particleEmitter, void *sourceHalfword) {
    particleEmitter->mStartLife = *(u16 *) sourceHalfword;
}

void *CreateEmitterAtWithHalfword(u32 resourceId, Vector &position, void *callbackData) {
    return CreateEmitterAtWithOptionalCallback(resourceId, &position, callbackData, StoreEmitterHalfword);
}

ParticleEmitter *GetEmitterByHandleUnchecked(u32 handle) {
    return FindEmitterEntry(&gEmitterManagers->mEntryTable, handle)->mEmitter;
}

u32 KeepOrAddEmitterEntry(u32 handle, u32 emitterIndex, const Vector &position, const s16 *optionalHalfwords,
                          const s32 *optionalWord, const s16 *optionalHalfword, EmitterKeeper *keeper) {
    Vector wrappedPosition = position;
    EmitterEntryTable *table;
    EmitterEntry *entry;
    ParticleEmitter *emitter;
    EmitterKeeper *entryKeeper;

    if (GetMainFunctionIndex() == 0) {
        gWrapPositionFunc(&wrappedPosition, 1);
    }
    table = &gEmitterManagers->mEntryTable;
    entry = FindEmitterEntry(table, handle);
    if (entry != NULL) {
        entry->mIsKept = 1;
        emitter = entry->mEmitter;
        emitter->mPosition.x = wrappedPosition.x + emitter->mResource->mEmitterSettings->mPositionOffset.x;
        emitter->mPosition.y = wrappedPosition.y + emitter->mResource->mEmitterSettings->mPositionOffset.y;
        emitter->mPosition.z = wrappedPosition.z + emitter->mResource->mEmitterSettings->mPositionOffset.z;
        if (optionalHalfwords != NULL) {
            emitter->mAxis.x = optionalHalfwords[0];
            emitter->mAxis.y = optionalHalfwords[1];
            emitter->mAxis.z = optionalHalfwords[2];
        }
        if (optionalWord != NULL) {
            emitter->mPlaneYOverride = *optionalWord;
        }
        if (optionalHalfword != NULL) {
            emitter->mStartSize = *optionalHalfword;
        }
        entryKeeper = entry->mKeeper;
        if (entryKeeper != NULL) {
            entryKeeper->InitStartedRecord(emitter);
        }
        return entry->mHandle;
    }
    return AddEmitterEntry(table, emitterIndex, &wrappedPosition, optionalHalfwords, optionalWord, optionalHalfword,
                           keeper);
}

u32 KeepOrCreateSecondEmitterEntry(u32 handle, u32 emitterIndex, Vector &position, const s16 *optionalHalfwords,
                                   const s32 *optionalWord, const s16 *optionalHalfword, EmitterKeeper *keeper) {
    SPLManager *secondEmitterManager = gEmitterManagers->mSecondEmitterManager;
    u32 newHandle;

    if (secondEmitterManager == NULL) {
        return 0;
    }
    gActiveEmitterManager = secondEmitterManager;
    newHandle = KeepOrAddEmitterEntry(handle, emitterIndex, position, optionalHalfwords, optionalWord, optionalHalfword,
                                      keeper);
    gActiveEmitterManager = gEmitterManagers->mFirstEmitterManager;
    return newHandle;
}

u32 KeepEmitterWithStopEmitExpireKeeper(u32 handle, u32 emitterIndex, s32 positionX, s32 positionY, s32 positionZ,
                                        s16 *optionalHalfwords) {
    Vector position;

    position.x = positionX;
    position.y = positionY;
    position.z = positionZ;
    return KeepOrAddEmitterEntry(handle, emitterIndex, position, optionalHalfwords, NULL, NULL,
                                 &gEmitterManagers->mStopEmitExpireKeeper);
}

u32 KeepEmitterWithExpireAllKeeper(u32 handle, u32 emitterIndex, s32 positionX, s32 positionY, s32 positionZ,
                                   s16 *optionalHalfwords) {
    Vector position;

    position.x = positionX;
    position.y = positionY;
    position.z = positionZ;
    return KeepOrAddEmitterEntry(handle, emitterIndex, position, optionalHalfwords, NULL, NULL,
                                 &gEmitterManagers->mExpireAllKeeper);
}

void KeepEmitter227At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter227Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter227Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 227, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter227Slot.mHandle = newHandle;
}

void KeepEmitter213At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter213Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter213Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 213, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter213Slot.mHandle = newHandle;
}

void KeepEmitter212At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter212Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter212Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 212, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter212Slot.mHandle = newHandle;
}

void KeepEmitters113And114At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter113Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter113Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 113, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter113Slot.mHandle = newHandle;
    emitterManagers = gEmitterManagers;
    handle = emitterManagers->mEmitter114Slot.mHandle;
    keeper = &emitterManagers->mEmitter114Slot.mKeeper;
    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 114, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter114Slot.mHandle = newHandle;
}

void KeepEmitters111And112At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter111Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter111Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 111, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter111Slot.mHandle = newHandle;
    emitterManagers = gEmitterManagers;
    handle = emitterManagers->mEmitter112Slot.mHandle;
    keeper = &emitterManagers->mEmitter112Slot.mKeeper;
    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 112, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter112Slot.mHandle = newHandle;
}

void KeepEmitter235At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter235Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter235Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 235, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter235Slot.mHandle = newHandle;
}

u32 KeepEmitter207At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter207Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter207Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 207, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter207Slot.mHandle = newHandle;
    return gEmitterManagers->mEmitter207Slot.mHandle;
}

void KeepEmitter156At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitter156Slot.mHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitter156Slot.mKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 156, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitter156Slot.mHandle = newHandle;
}

void KeepEmitter218At(s32 positionX, s32 positionY, s32 positionZ) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;
    u32 handle = emitterManagers->mEmitOnStartHandle;
    EmitterKeeper *keeper = &emitterManagers->mEmitOnStartExpireKeeper;
    u32 newHandle;

    {
        Vector position;

        position.x = positionX;
        position.y = positionY;
        position.z = positionZ;
        newHandle = KeepOrAddEmitterEntry(handle, 218, position, NULL, NULL, NULL, keeper);
    }
    gEmitterManagers->mEmitOnStartHandle = newHandle;
}

void CreateEmitters118To120At(Vector &position) {
    CreateEmitterAt(118, &position);
    CreateEmitterAt(119, &position);
    CreateEmitterAt(120, &position);
}

void CreateEmitters121And122At(Vector &position) {
    CreateEmitterAt(121, &position);
    CreateEmitterAt(122, &position);
}

void CreateEmitters165And166At(Vector &position) {
    CreateEmitterAt(165, &position);
    CreateEmitterAt(166, &position);
}

void CreateEmitters161And162At(Vector &position) {
    CreateEmitterAt(161, &position);
    CreateEmitterAt(162, &position);
}

void CreateEmitters163And164At(Vector &position) {
    CreateEmitterAt(163, &position);
    CreateEmitterAt(164, &position);
}

void *CreateSecondEmitterAt(u32 resourceId, Vector &position) {
    Vector wrappedPosition = position;

    if (GetMainFunctionIndex() == 0) {
        gWrapPositionFunc(&wrappedPosition, 1);
    }
    return SPLManager_CreateEmitter(gEmitterManagers->mSecondEmitterManager, resourceId, &wrappedPosition);
}

void *CreateSecondManagerEmitterWithWord(u32 resourceId, Vector &position, void *callbackData) {
    SPLManager *secondEmitterManager = gEmitterManagers->mSecondEmitterManager;
    void *createdEmitter;

    if (secondEmitterManager == NULL) {
        return NULL;
    }
    gActiveEmitterManager = secondEmitterManager;
    createdEmitter =
        CreateEmitterAtWithOptionalCallback(resourceId, &position, callbackData, StoreEmitterWordForSecondManager);
    gActiveEmitterManager = gEmitterManagers->mFirstEmitterManager;
    return createdEmitter;
}

ParticleEmitter *FindEmitterByHandle(u32 handle) {
    ParticleEmitter *foundEmitter = NULL;
    EmitterEntryTable *entryTable = &gEmitterManagers->mEntryTable;
    EmitterEntry *emitterEntry;

    if (entryTable != NULL) {
        emitterEntry = FindEmitterEntry(entryTable, handle);
        if (emitterEntry != NULL) {
            foundEmitter = emitterEntry->mEmitter;
        }
    }
    return foundEmitter;
}

// Sets emitter flag value 2; the library emits periodically only while that bit is clear.
BOOL TryStopEmitByHandle(u32 handle) {
    ParticleEmitter *particleEmitter = FindEmitterByHandle(handle);
    BOOL result = FALSE;

    if (particleEmitter != NULL) {
        particleEmitter->mUnk_24 |= 2;
        result = TRUE;
    }
    return result;
}

BOOL TryStopEmitInSecondManager(u32 handle) {
    BOOL result;
    SPLManager *secondEmitterManager = gEmitterManagers->mSecondEmitterManager;

    if (secondEmitterManager == NULL) {
        return FALSE;
    }
    gActiveEmitterManager = secondEmitterManager;
    result = TryStopEmitByHandle(handle);
    gActiveEmitterManager = gEmitterManagers->mFirstEmitterManager;
    return result;
}

void SetEmitterWordByHandle(u32 handle, s32 value) {
    ParticleEmitter *particleEmitter = FindEmitterByHandle(handle);

    if (particleEmitter != NULL) {
        particleEmitter->mEmitRate = value;
    }
}

void SetEmitterHalfwordByHandle(u32 handle, u16 value) {
    ParticleEmitter *particleEmitter = FindEmitterByHandle(handle);

    if (particleEmitter != NULL) {
        particleEmitter->mStartLife = value;
    }
}

u32 KeepOrAddEmitterEntryEx(u32 handle, u32 emitterIndex, Vector &position, s16 *optionalHalfwords, s32 *optionalWord,
                            s16 *optionalHalfword, s16 *secondOptionalHalfword, EmitterKeeper *keeper) {
    u32 newHandle = KeepOrAddEmitterEntry(handle, emitterIndex, position, optionalHalfwords, optionalWord,
                                          optionalHalfword, keeper);
    EmitterEntry *emitterEntry = FindEmitterEntry(&gEmitterManagers->mEntryTable, handle);

    if (emitterEntry != NULL && secondOptionalHalfword != NULL) {
        ParticleEmitter *particleEmitter = emitterEntry->mEmitter;

        if (particleEmitter != NULL) {
            particleEmitter->mAxisSpeed = *secondOptionalHalfword;
        }
    }
    return newHandle;
}

void SetSecondManagerPolygonAttrBits(s32 polygonAttrBits) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;

    if (emitterManagers == NULL) {
        return;
    }
    if (emitterManagers->mSecondEmitterManager != NULL) {
        emitterManagers->mSecondEmitterManager->mMiscPolygonAttr = polygonAttrBits;
    }
}

void ClearSecondManagerPolygonAttrBits(void) {
    EmitterManagerHolder *emitterManagers = gEmitterManagers;

    if (emitterManagers == NULL) {
        return;
    }
    if (emitterManagers->mSecondEmitterManager != NULL) {
        emitterManagers->mSecondEmitterManager->mMiscPolygonAttr = 0;
    }
}

void SkipNextEmitterAdvance(void) {
    if (gEmitterManagers != NULL) {
        gEmitterAdvanceAllowed = 0;
    }
}

void EmitterKeeper::InitStartedRecord(ParticleEmitter *particleEmitter) {}

BOOL EmitterKeeper::TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept) {
    return TRUE;
}

EmitOnStartKeeper::EmitOnStartKeeper() {
    mKeptEmitFraction = 0;
}

void EmitOnStartKeeper::InitStartedRecord(ParticleEmitter *particleEmitter) {
    particleEmitter->mUnk_24 |= 2;
    particleEmitter->mEmitRemainder = mKeptEmitFraction;
    EmitParticlesFromManagerList(gActiveEmitterManager, particleEmitter);
}

BOOL EmitOnStartKeeper::TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept) {
    mKeptEmitFraction = particleEmitter->mEmitRemainder;
    return TRUE;
}

BOOL EmitOnStartExpireKeeper::TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept) {
    ParticleInstance *node = particleEmitter->mParticles.mFront;

    while (node != NULL) {
        if (IsInFlaggedTileOrBelowLimit(node->mOffset.x + node->mEmitterPosition.x,
                                        node->mOffset.y + node->mEmitterPosition.y, NULL, -1) == 0) {
            node->mAge = node->mLife;
        }
        node = node->mNext;
    }
    return EmitOnStartKeeper::TryKeepRecord(particleEmitter, isKept);
}

BOOL StopEmitExpireKeeper::TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept) {
    ParticleInstance *node = particleEmitter->mParticles.mFront;

    if (isKept != 0) {
        particleEmitter->mUnk_24 &= ~2;
    } else {
        particleEmitter->mUnk_24 |= 2;
        if (node == NULL) {
            return FALSE;
        }
    }
    while (node != NULL) {
        if (IsInFlaggedTileOrBelowLimit(node->mOffset.x + node->mEmitterPosition.x,
                                        node->mOffset.y + node->mEmitterPosition.y, NULL, -1) == 0) {
            node->mAge = node->mLife;
        }
        node = node->mNext;
    }
    return TRUE;
}

BOOL ExpireAllKeeper::TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept) {
    if (isKept == 0) {
        ParticleInstance *node = particleEmitter->mParticles.mFront;
        while (node != NULL) {
            node->mAge = node->mLife;
            node = node->mNext;
        }
        node = particleEmitter->mChildParticles.mFront;
        while (node != NULL) {
            node->mAge = node->mLife;
            node = node->mNext;
        }
        return FALSE;
    }
    return TRUE;
}

EmitterKeeper *GetEmitterKeeper(void) {
    if (gEmitterManagers != NULL) {
        return &gEmitterManagers->mExpireAllKeeper;
    }
    return NULL;
}

s32 CreateEmitterEntry(EmitterEntry *emitterEntry, u32 handle, u32 emitterIndex, Vec3 *position,
                       const s16 *optionalHalfwords, const s32 *optionalWord, const s16 *optionalHalfword,
                       EmitterKeeper *emitterKeeper) {
    SPLManager *activeEmitterManager = gActiveEmitterManager;
    Unk0204f4e0R *emitterBlock = activeEmitterManager->mResources[emitterIndex].mEmitterSettings;
    emitterBlock->mFlags.mEndsAtDuration = 0;
    emitterEntry->mEmitter = SPLManager_CreateEmitter(activeEmitterManager, emitterIndex, position);
    if (emitterEntry->mEmitter == NULL) {
        return 0;
    }
    emitterBlock->mEmitDuration = 0;
    if (optionalHalfwords != NULL) {
        ParticleEmitter *emitter = emitterEntry->mEmitter;
        emitter->mAxis.x = optionalHalfwords[0];
        emitter->mAxis.y = optionalHalfwords[1];
        emitter->mAxis.z = optionalHalfwords[2];
    }
    if (optionalWord != NULL) {
        emitterEntry->mEmitter->mPlaneYOverride = *optionalWord;
    }
    if (optionalHalfword != NULL) {
        emitterEntry->mEmitter->mStartSize = *optionalHalfword;
    }
    if (emitterKeeper != NULL) {
        emitterKeeper->InitStartedRecord(emitterEntry->mEmitter);
    }
    emitterEntry->mHandle = handle;
    emitterEntry->mEmitterIndex = emitterIndex;
    emitterEntry->mIsKept = 1;
    emitterEntry->mKeeper = emitterKeeper;
    emitterEntry->mPrev = NULL;
    emitterEntry->mNext = NULL;
    return 1;
}

void FreeEmitterEntry(EmitterEntry *entry) {
    entry->mEmitter->mUnk_24 = (entry->mEmitter->mUnk_24 & ~1) | 1;
    entry->mHandle = 0;
}

void ClearEmitterEntryTable(EmitterEntryTable *table) {
    EmitterEntry *entry = table->mEntries;
    s32 i;
    EmitterEntry *entryCursor = &table->mEntries[64];
    do {
        entry->mHandle = 0;
        entry++;
    } while (entry != &table->mEntries[64]);
    table->mLastHandle = 0;
    table->mSearchStartIndex = 0;
    for (i = 0; i < 16; i++) {
        table->mChainHeads[i] = NULL;
    }
}

void RemoveDiscardedEmitterEntries(EmitterEntryTable *table) {
    EmitterEntry *entry = table->mEntries;
    s32 i;
    for (i = 0; i < gEmitterEntryCount; i++, entry++) {
        if (entry->mHandle == 0) {
            continue;
        }
        if (entry->mKeeper != NULL) {
            s32 keptBefore = (entry->mIsKept == 1) ? 1 : 0;
            if (entry->mKeeper->TryKeepRecord(entry->mEmitter, keptBefore) != 0) {
                entry->mIsKept = 1;
            }
        }
        s32 keptAfter = (entry->mIsKept == 1) ? 1 : 0;
        if (keptAfter != 0) {
            entry->mIsKept = 0;
        } else {
            UnlinkAndFreeEmitterEntry(table, entry);
            table->mSearchStartIndex = i;
        }
    }
}

void RemoveAllEmitterEntries(EmitterEntryTable *table) {
    EmitterEntry *entry = table->mEntries;
    s32 i;
    for (i = 0; i < gEmitterEntryCount; i++, entry++) {
        if (entry->mHandle != 0) {
            entry->mIsKept = 0;
            UnlinkAndFreeEmitterEntry(table, entry);
            table->mSearchStartIndex = i;
        }
    }
}

EmitterEntry *FindEmitterEntry(EmitterEntryTable *table, u32 handle) {
    if (handle == 0) {
        return NULL;
    }
    EmitterEntry *entry = table->mChainHeads[handle & EMITTER_ENTRY_HANDLE_CHAIN_MASK];
    while (entry != NULL) {
        if (handle == entry->mHandle) {
            return entry;
        }
        entry = entry->mNext;
    }
    return NULL;
}

s32 AddEmitterEntry(EmitterEntryTable *emitterEntryTable, u32 emitterIndex, Vec3 *position,
                    const s16 *optionalHalfwords, const s32 *optionalWord, const s16 *optionalHalfword,
                    EmitterKeeper *emitterKeeper) {
    s32 i;
    for (i = 0; i < gEmitterEntryCount; i++) {
        if (emitterEntryTable->mEntries[emitterEntryTable->mSearchStartIndex].mHandle == 0) {
            emitterEntryTable->mLastHandle++;
            if (emitterEntryTable->mLastHandle == 0) {
                emitterEntryTable->mLastHandle++;
            }
            if (CreateEmitterEntry(&emitterEntryTable->mEntries[emitterEntryTable->mSearchStartIndex],
                                   emitterEntryTable->mLastHandle, emitterIndex, position, optionalHalfwords,
                                   optionalWord, optionalHalfword, emitterKeeper) == 0) {
                return 0;
            }
            LinkEmitterEntry(emitterEntryTable, &emitterEntryTable->mEntries[emitterEntryTable->mSearchStartIndex]);
            return emitterEntryTable->mLastHandle;
        }
        emitterEntryTable->mSearchStartIndex = (emitterEntryTable->mSearchStartIndex + 1) % gEmitterEntryCount;
    }
    return 0;
}

void LinkEmitterEntry(EmitterEntryTable *table, EmitterEntry *entry) {
    u32 chainIndex = entry->mHandle & EMITTER_ENTRY_HANDLE_CHAIN_MASK;
    EmitterEntry *chainHead = table->mChainHeads[chainIndex];
    if (chainHead == NULL) {
        table->mChainHeads[chainIndex] = entry;
    } else {
        chainHead->mPrev = entry;
        entry->mNext = table->mChainHeads[chainIndex];
        table->mChainHeads[chainIndex] = entry;
    }
}

void UnlinkAndFreeEmitterEntry(EmitterEntryTable *table, EmitterEntry *entry) {
    EmitterEntry *prev = entry->mPrev;
    EmitterEntry *next = entry->mNext;
    if (prev == NULL) {
        table->mChainHeads[entry->mHandle & EMITTER_ENTRY_HANDLE_CHAIN_MASK] = next;
    } else {
        prev->mNext = next;
    }
    if (next != NULL) {
        next->mPrev = prev;
    }
    FreeEmitterEntry(entry);
}

u16 gFirstMaxParticles;
u16 gFirstMaxEmitters;
u16 gSecondMaxEmitters;
u16 gEmitterEntryCount;
u16 gSecondMaxParticles;
u32 gEmitterPoolCursor;
u32 gEmitterPoolEnd;
LoadedFile *gMgvsEmitterResourceFile;
SPLManager *gActiveEmitterManager;
EmitterManagerHolder *gEmitterManagers;
LoadedFile *gEmitterResourceFile;
u32 *gEmitterPool;
