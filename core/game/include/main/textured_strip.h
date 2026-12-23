#pragma once

#include "types.h"
#include "particle_system.h"
#include "main/second_startup_screen.h"
#include "main/wireless_connection_stages.h"
#include "render_object_resources_5.h"
struct SPLManager;
struct ParticleInstance;

class Vector;
struct TouchRecord {
    /* 00 */ u8 mDown;
    /* 01 */ u8 mDownChanged;
    /* 02 */ u8 mX;
    /* 03 */ u8 mY;
};

struct TouchSource {
    /* 00 */ u8 pad_00[4];
    /* 04 */ TouchData mTouch;
};

struct TouchRect {
    /* 00 */ s32 mId;
    /* 04 */ u8 mRectMinX;
    /* 05 */ u8 mRectMinY;
    /* 06 */ u8 mRectLimitX;
    /* 07 */ u8 mRectLimitY;
};

struct ParticleEmitter;

class EmitterKeeper {
public:
    virtual void InitStartedRecord(ParticleEmitter *particleEmitter);
    virtual BOOL TryKeepRecord(ParticleEmitter *particleEmitter, s32 isKept);
};

#define EMITTER_ENTRY_HANDLE_CHAIN_MASK 15

struct EmitterEntry {
    /* 00 */ u32 mHandle;
    /* 04 */ s32 mEmitterIndex;
    /* 08 */ u8 mIsKept;
    /* 09 */ u8 pad_09[3];
    /* 0c */ ParticleEmitter *mEmitter;
    /* 10 */ EmitterKeeper *mKeeper;
    /* 14 */ EmitterEntry *mPrev;
    /* 18 */ EmitterEntry *mNext;
};

struct EmitterEntryTable;
void ClearEmitterEntryTable(EmitterEntryTable *table);

struct EmitterEntryTable {
    EmitterEntryTable() {
        ClearEmitterEntryTable(this);
    }

    /* 000 */ s32 mLastHandle;
    /* 004 */ u8 mSearchStartIndex;
    /* 005 */ u8 pad_05[3];
    /* 008 */ EmitterEntry mEntries[64];
    /* 708 */ EmitterEntry *mChainHeads[16];
};

extern u16 *gStripPoints;
extern u32 *gStripTextureCoords;
extern u32 gStripTextureImageParam;
extern s32 gStripPointCount;
extern u32 gStripTexturePaletteBase;
extern Vector gStripScale;
extern TouchRecord gTouchRecords[];
extern TouchSource *gTouchSources[];

extern "C" {}

void SetNodeTranslationAndRotateZ(NNSG3dRS *renderState);
void DrawTexturedStripVertices(void);
void DrawTexturedStrip(Vector *translationSource);
BOOL TryGetChangedDownTouchIndex(u32 *outIndex);
BOOL TryGetDownTouchIndex(u32 *outIndex);
void SetTouchRecordFromBytes(s32 slotIndex, u8 down, u8 touchX, u8 touchY);
void SetTouchRecordFromTouchData(s32 slotIndex, TouchData touch);
void UpdateTouchRecords(void);
void InitTouchAndClearSourcePointers(void);
s32 GetTouchRectIdAtPoint(TouchRect *rects, u32 pointX, u32 pointY);
void RefreshTouchState(void);
void ClearTouchState(void);
void UnlinkAndFreeEmitterEntry(EmitterEntryTable *table, EmitterEntry *entry);
void LinkEmitterEntry(EmitterEntryTable *table, EmitterEntry *entry);
s32 AddEmitterEntry(EmitterEntryTable *emitterEntryTable, u32 emitterIndex, Vec3 *position,
                    const s16 *optionalHalfwords, const s32 *optionalWord, const s16 *optionalHalfword,
                    EmitterKeeper *emitterKeeper);
EmitterEntry *FindEmitterEntry(EmitterEntryTable *table, u32 handle);
void RemoveAllEmitterEntries(EmitterEntryTable *table);
void RemoveDiscardedEmitterEntries(EmitterEntryTable *table);
void FreeEmitterEntry(EmitterEntry *entry);
s32 CreateEmitterEntry(EmitterEntry *emitterEntry, u32 handle, u32 emitterIndex, Vec3 *position,
                       const s16 *optionalHalfwords, const s32 *optionalWord, const s16 *optionalHalfword,
                       EmitterKeeper *emitterKeeper);
EmitterKeeper *GetEmitterKeeper(void);
