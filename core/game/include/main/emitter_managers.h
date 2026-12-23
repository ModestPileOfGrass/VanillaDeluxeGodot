#pragma once

#include "types.h"
#include "main/textured_strip.h"

struct ParticleEmitter;

class Vector;

u32 KeepOrAddEmitterEntryEx(u32 handle, u32 emitterIndex, Vector &position, s16 *optionalHalfwords, s32 *optionalWord,
                            s16 *optionalHalfword, s16 *secondOptionalHalfword, EmitterKeeper *keeper);

BOOL TryStopEmitInSecondManager(u32 handle);

BOOL TryStopEmitByHandle(u32 handle);

ParticleEmitter *FindEmitterByHandle(u32 handle);

u32 KeepEmitter207At(s32 positionX, s32 positionY, s32 positionZ);

u32 KeepEmitterWithExpireAllKeeper(u32 handle, u32 emitterIndex, s32 positionX, s32 positionY, s32 positionZ,
                                   s16 *optionalHalfwords);

u32 KeepEmitterWithStopEmitExpireKeeper(u32 handle, u32 emitterIndex, s32 positionX, s32 positionY, s32 positionZ,
                                        s16 *optionalHalfwords);

u32 KeepOrCreateSecondEmitterEntry(u32 handle, u32 emitterIndex, Vector &position, const s16 *optionalHalfwords,
                                   const s32 *optionalWord, const s16 *optionalHalfword, EmitterKeeper *keeper);

u32 KeepOrAddEmitterEntry(u32 handle, u32 emitterIndex, const Vector &position, const s16 *optionalHalfwords,
                          const s32 *optionalWord, const s16 *optionalHalfword, EmitterKeeper *keeper);

ParticleEmitter *GetEmitterByHandleUnchecked(u32 handle);

struct LoadedFile;

struct ParticleFileHeader;

class EmitterManagerHolder;

// SecondResourceRow: pairs a particle resource file id with a flat item index.
struct SecondResourceRow {
    /* 00 */ u32 mFileId;
    /* 04 */ s32 mFlatItemIndex;
};

typedef void (*ParticleEmitterStoreFn)(ParticleEmitter *, void *);

void SkipNextEmitterAdvance(void);

void ClearSecondManagerPolygonAttrBits(void);

void SetSecondManagerPolygonAttrBits(s32 polygonAttrBits);

void SetEmitterHalfwordByHandle(u32 handle, u16 value);

void SetEmitterWordByHandle(u32 handle, s32 value);

void *CreateSecondManagerEmitterWithWord(u32 resourceId, Vector &position, void *callbackData);

void *CreateSecondEmitterAt(u32 resourceId, Vector &position);

void CreateEmitters163And164At(Vector &position);

void CreateEmitters161And162At(Vector &position);

void CreateEmitters165And166At(Vector &position);

void CreateEmitters121And122At(Vector &position);

void CreateEmitters118To120At(Vector &position);

void KeepEmitter218At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitter156At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitter235At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitters111And112At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitters113And114At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitter212At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitter213At(s32 positionX, s32 positionY, s32 positionZ);

void KeepEmitter227At(s32 positionX, s32 positionY, s32 positionZ);

void *CreateEmitterAtWithHalfword(u32 resourceId, Vector &position, void *callbackData);

void StoreEmitterHalfword(ParticleEmitter *particleEmitter, void *sourceHalfword);

// EmitOnStartKeeper: emits particles when its record starts and saves and restores one emitter value.
class EmitOnStartKeeper : public EmitterKeeper {
public:
    EmitOnStartKeeper();
    virtual void InitStartedRecord(ParticleEmitter *particleEmitter);
    virtual BOOL TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept);

    /* 04 */ s16 mKeptEmitFraction;
};

class ExpireAllKeeper : public EmitterKeeper {
public:
    virtual BOOL TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept);
};

class EmitOnStartExpireKeeper : public EmitOnStartKeeper {
public:
    virtual BOOL TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept);
};

class StopEmitExpireKeeper : public EmitterKeeper {
public:
    virtual BOOL TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept);
};

struct KeptEmitterSlot {
    /* 00 */ u32 mHandle;
    /* 04 */ EmitOnStartKeeper mKeeper;
};

class EmitterManagerHolder {
public:
    EmitterManagerHolder();
    virtual ~EmitterManagerHolder();
    void AdvanceEmitterManagers();
    void InitSecondEmitterManager();
    void InitEmitterManagers(s32 resourceFileIndex);

    /* 04 */ LoadedFile *mFirstResourceFile;
    /* 08 */ LoadedFile *mSecondResourceFile;
    /* 0c */ SPLManager *mFirstEmitterManager;
    /* 10 */ SPLManager *mSecondEmitterManager;
    /* 14 */ EmitterEntryTable mEntryTable;
    /* 75c */ KeptEmitterSlot mEmitter227Slot;
    /* 768 */ u32 mEmitOnStartHandle;
    /* 76c */ EmitOnStartExpireKeeper mEmitOnStartExpireKeeper;
    /* 774 */ StopEmitExpireKeeper mStopEmitExpireKeeper;
    /* 778 */ ExpireAllKeeper mExpireAllKeeper;
    /* 77c */ KeptEmitterSlot mEmitter213Slot;
    /* 788 */ KeptEmitterSlot mEmitter212Slot;
    /* 794 */ KeptEmitterSlot mEmitter113Slot;
    /* 7a0 */ KeptEmitterSlot mEmitter114Slot;
    /* 7ac */ KeptEmitterSlot mEmitter111Slot;
    /* 7b8 */ KeptEmitterSlot mEmitter112Slot;
    /* 7c4 */ KeptEmitterSlot mEmitter235Slot;
    /* 7d0 */ KeptEmitterSlot mEmitter207Slot;
    /* 7dc */ KeptEmitterSlot mUnk_7dc;
    /* 7e8 */ KeptEmitterSlot mEmitter156Slot;
};

extern u8 gEmitterAdvanceAllowed;

extern const u32 gFirstResourceFileIds[3];

extern const SecondResourceRow gSecondResourceRows[9];

class ReactiveObject;

void AllocTextureOffsetFromEnd(u32 *offsetOut, s32 size);

ParticleEmitter *CreateEmitterAtWithWord(u32 resourceId, Vector *position, void *callbackData);

void StoreEmitterWord(ParticleEmitter *particleEmitter, void *sourceWord);

void StoreEmitterWordForSecondManager(ParticleEmitter *particleEmitter, void *sourceWord);

ParticleEmitter *CreateEmitterAtWithThreeHalfwords(u32 resourceId, Vector *position, void *callbackData);

void StoreEmitterThreeHalfwords(ParticleEmitter *particleEmitter, void *sourceHalfwords);

ParticleEmitter *CreateEmitterAtWithOptionalCallback(u32 resourceId, Vector *position, void *callbackData,
                                                     ParticleEmitterStoreFn storeFn);

ParticleEmitter *CreateEmitterAt(u32 resourceId, Vector *position);

void DrawEmitterManagers(void);

u32 LookupSecondResourceFileId(void);

const SecondResourceRow *FindSecondResourceRow(s32 flatIndex);

u32 AllocEmitterPoolBytes(s32 byteCount);

void RefreshRectIdAtWrapper(ReactiveObject *reactiveObject, Vector *position);

s32 AllocTextureOffsetFromEndCallback(s32 size);

LoadedFile *GetEmitterResourceFile(void);

void SetEmitterResourceFile(LoadedFile *loadedFile);

LoadedFile *GetMgvsEmitterResourceFile(void);

void SetMgvsEmitterResourceFile(LoadedFile *loadedFile);

BOOL IsKindNumberWithoutOverlay(u32 kindNumber);

BOOL IsKindNumberInOv128Range(u32 kindNumber);

extern u16 gFirstMaxEmitters;
extern u16 gSecondMaxEmitters;
extern u16 gFirstMaxParticles;
extern u16 gEmitterEntryCount;
extern u16 gSecondMaxParticles;
extern u32 *gEmitterPool;
extern u32 gEmitterPoolCursor;
extern LoadedFile *gMgvsEmitterResourceFile;
extern SPLManager *gActiveEmitterManager;
extern u32 gEmitterPoolEnd;
extern EmitterManagerHolder *gEmitterManagers;
extern LoadedFile *gEmitterResourceFile;
