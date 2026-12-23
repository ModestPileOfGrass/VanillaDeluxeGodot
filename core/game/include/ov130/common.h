#pragma once
#include "types.h"
#include "sound_player_control.h"

struct NNSSndArc;

struct NNSSndHeap;

struct Quaternion;

typedef struct SoundEntry {
    void StopEntry();
    void StartEntry(s32 entryId, s32 archiveIndex, s32 index, s16 frameCount);
    /* 00 */ s32 mId;
    /* 04 */ s16 mStopFrameCount;
    /* 06 */ u8 mIsRenewed;
    /* 07 */ u8 pad_07[0x1];
    /* 08 */ NNSSndHandle mHandle;
    /* 0c */ struct SoundEntry *mPrev;
    /* 10 */ struct SoundEntry *mNext;
} SoundEntry;

typedef struct SoundEntryPool {
    SoundEntryPool();
    void RemoveEntry(SoundEntry *entry);
    void AddEntryToBucket(SoundEntry *entry);
    s32 StartEntryInFreeSlot(s32 archiveIndex, s32 index, s16 frameCount);
    SoundEntry *FindEntryById(s32 entryId);
    void ExpireEntriesNotRenewed();
    void InitEntrySndHandles();
    void InitEntries();
    /* 000 */ s32 mLastId;
    /* 004 */ u8 mFreeSearchIndex;
    /* 005 */ u8 pad_005[0x3];
    /* 008 */ SoundEntry mEntries[64];
    /* 508 */ SoundEntry *mBucketHeads[16];
    /* 548 */ u8 pad_548[0x18];
} SoundEntryPool;

extern SoundEntryPool gSoundEntryPool;

void ResetVramAllocators(void);

typedef struct WindowEdgeRow {
    /* 00 */ u8 mFirstRightEdge;
    /* 01 */ u8 mFirstLeftEdge;
    /* 02 */ u8 mSecondRightEdge;
    /* 03 */ u8 mSecondLeftEdge;
} WindowEdgeRow;

extern WindowEdgeRow gWindowEdgeTables[2][192];
