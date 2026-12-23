#pragma once

#include "types.h"
#include "autoload_2/process_kinds.h"

class ScreenTransitionHolder;

class Process;

struct StaffrollEntryFlags {
    /* 00 */ u32 mWords[4];
};

#define WORLD_FLAG_ROAMING_ENTRIES_STORED 1
#define WORLD_FLAG_INTRO_SCRIPT_STARTED 2
#define WORLD_FLAG_FIRST_NODE_SCRIPT_STARTED 4
#define WORLD_FLAG_SECOND_NODE_SCRIPT_STARTED 8
#define WORLD_FLAG_THIRD_NODE_SCRIPT_STARTED 0x10
#define WORLD_FLAG_FOURTH_NODE_SCRIPT_STARTED 0x20
#define WORLD_FLAGS_ALL_SCRIPTS_STARTED 0x3e
#define WORLD_FLAG_MAP_ENTERED 0x40
#define WORLD_FLAG_FIRST_NODE_MESSAGE_SET 0x100
#define WORLD_FLAG_SECOND_NODE_MESSAGE_SET 0x200
#define WORLD_FLAG_THIRD_NODE_MESSAGE_SET 0x400
#define WORLD_FLAG_FOURTH_NODE_MESSAGE_SET 0x800
#define WORLD_FLAG_SET_WITH_SCENE_REQUEST 0x80
#define WORLD_FLAG_KINOKO_SET 0x1000

struct WorldFlagWords {
    /* 00 */ u16 mWords[8];
};

struct FirstEntryFlagsTable {
    /* 00 */ u8 mFlagsByEntry[8][25];
};

struct SecondEntryFlagsTable {
    /* 00 */ u8 mFlagsByEntry[8][30];
};

struct RoamingEntryTable {
    /* 00 */ u8 mEntries[8][2][2];
};

#define SLOT_SAVE_PROGRESS_VERSION_TAG 0x30303037
#define SLOT_SAVE_PROGRESS_RESET_LIVES_REMAINING 5
// Bits of SlotSaveProgress::mProgressFlags.
#define PROGRESS_FLAG_FIRST_NODES_HIGH_SET 1
#define PROGRESS_FLAG_SECOND_PATHS_HIGH_SET 2
#define PROGRESS_FLAG_SECOND_REQUIRED_HIGH_SET 4
#define PROGRESS_FLAG_FIRST_NODES_LOW_SET 8
#define PROGRESS_FLAG_SECOND_TOTAL_REACHED 0x10
#define PROGRESS_FLAG_CHOICE_STARTED 0x20
#define PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT 0x80
#define PROGRESS_FLAG_FIRST_KIND_HIGH_SET 0x100
#define PROGRESS_FLAG_CHILD_BLOCK_FIRST 0x80000
#define PROGRESS_FLAG_CHILD_BLOCK_SECOND 0x100000
#define PROGRESS_FLAG_CHILD_BLOCK_THIRD 0x200000
#define PROGRESS_FLAG_CHILD_BLOCK_FOURTH 0x400000

struct SlotSaveProgress {
    /* 00 */ u32 mVersionTag;
    /* 04 */ u32 mWrittenBits;
    /* 08 */ u32 mProgressFlags;
    /* 0c */ u32 mLivesRemaining;
    /* 10 */ u32 mCoinCount;
    /* 14 */ u32 mScore;
    /* 18 */ u32 mFirstLowBitTotal;
    /* 1c */ u32 mSecondTotal;
    /* 20 */ u32 mWorldIndex;
    /* 24 */ u32 mLastWorldIndex;
    /* 28 */ u32 mCourseIndex;
    /* 2c */ u32 mLastCourseIndex;
    /* 30 */ s32 mPower;
    /* 34 */ u32 mRunningScore;
    /* 38 */ u32 mUnk_38;
    /* 3c */ u32 mUnk_3c;
    /* 40 */ u32 mPrevWorldIndex;
};

struct SlotSaveBlock : SlotSaveProgress {
    /* 44 */ StaffrollEntryFlags mStaffrollEntryFlags;
    /* 54 */ u32 mUnk_54;
    /* 58 */ u32 mUnk_58;
    /* 5c */ u8 mUnk_5c;
    /* 5d */ u8 mUnk_5d;
    /* 5e */ u8 mUnk_5e;
    /* 5f */ u8 mUnk_5f;
    /* 60 */ WorldFlagWords mWorldFlags;
    /* 70 */ FirstEntryFlagsTable mFirstEntryFlags;
    /* 138 */ SecondEntryFlagsTable mSecondEntryFlags;
    /* 228 */ RoamingEntryTable mRoamingEntries;
};

#define VALUE_TABLE_BLOCK_VERSION_TAG 0x30303039
#define VALUE_TABLE_BLOCK_FLAG_DEFAULTS_PACKED 0x80000000
// Set in mDefaultsPackedFlags when the record defaults are packed after the blocks are read.
#define VALUE_TABLE_BLOCK_FLAG_PACKED_AFTER_READ 0x40000000

struct ValueTableBlock {
    /* 00 */ u32 mVersionTag;
    /* 04 */ u32 mDefaultsPackedFlags;
    /* 08 */ u8 mPackedValues[18][13];
    /* f2 */ u8 pad_f2[2];
};

#define SLOT_INDEX_BLOCK_VERSION_TAG 0x30303033

struct SlotIndexBlock {
    /* 00 */ u32 mVersionTag;
    /* 04 */ u32 mWrittenBits;
    /* 08 */ u32 mCaptureOutputLevel;
    /* 0c */ u32 mButtonLayout;
    /* 10 */ u32 mSlotIndex;
};

struct SaveCache : SlotSaveBlock {
    /* 248 */ ValueTableBlock mValueTableBlock;
    /* 33c */ SlotIndexBlock mSlotIndexBlock;
};

#define SLOT_SUMMARY_FLAG_WRITTEN 2
#define SLOT_SUMMARY_FLAG_CHOICE_STARTED 4
#define SLOT_SUMMARY_FLAG_FIRST_NODES_HIGH_SET 8
// Set when the second total, the second paths, the first kind and the four child blocks are all set in
// SlotSaveProgress::mProgressFlags.
#define SLOT_SUMMARY_FLAG_TOTAL_PATHS_BLOCKS_SET 0x10

struct SlotSummary {
    /* 00 */ u32 mStatusBits;
    /* 04 */ u32 mLivesRemaining;
    /* 08 */ u32 mCoinCount;
    /* 0c */ u32 mScore;
    /* 10 */ u32 mTotalsDifference;
    /* 14 */ u32 mWorldIndex;
};

extern SaveCache gSaveCache;
extern s32 gCourseSceneFrames;
extern s32 gCourseFrames;

extern u16 gRequestedKind;

extern ScreenTransitionHolder gScreenTransitionHolder;

extern "C" {
u32 GetCoinCount(s32 slotIndex);
u32 GetScore(s32 slotIndex);
s32 GetSlotPower(s32 slotIndex);
u32 GetSlotStoredPower(s32 slotIndex);
void SetCoinCount(s32 slotIndex, u32 coins);
void SetScore(s32 slotIndex, u32 score);
void SetSlotPower(s32 slotIndex, s8 value);
void SetSlotStoredPower(s32 slotIndex, u32 storedPower);
void RequestObjectAndFadeOut(u32 objectId, u32 objectArgument);
}

void ResetSlotsAndRememberedState(void);

void ResetSoundState(void);
void ResetSoundStateSeqCountAndGroupId(void);
void LoadBuildtimeText(void);
void NopAfterMainHeapCreate(void);
void ResetCourseFrameCounters(void);
void PackTableValue(u32 tableIndex, s32 valueIndex, u32 value);
// Result of the save block reads for which the callers reset the block and write it again.
#define BACKUP_READ_RESULT_RESET_AND_WRITE 3

u32 UnpackTableValue(u32 tableIndex, s32 valueIndex);
u32 TryWriteValueTableBlock(ValueTableBlock *block);
s32 ReadValueTableBlock(ValueTableBlock *buffer);
void ResetValueTableBlock(ValueTableBlock *block);
u32 TryResetAndWriteMarkedValueTable(void);
s32 GetObjectId9(s32 selectedIndex);
void RemoveMatchingRoamingEntry(u8 kind);
u32 IsNodeKindWorldFlagSet(void);
s32 ComputeTotalsDifference(void);
u8 GetCurrentCourseLowBit(u32 bitIndex);
u8 GetCurrentCourseLowBits(void);
u8 GetCourseLowBits(u32 worldIndex, u8 courseIndex);
void CombineCourseLowBits(u32 worldIndex, u32 courseIndex, u32 bits);
void RefreshSlotSummaries(SlotSummary *summaries);
void NopSlotSaveBlock(u32 slotIndex, SlotSaveBlock *slotSaveBlock);
u32 TryClearPositionsAndWriteSlot(u32 slotIndex, SlotSaveBlock *block);
u32 TryWriteMarkedSlotSaveBlockWrapper(u32 slotIndex, SlotSaveBlock *block);
void CopyGameCountersToCache(void);
u32 TryReadSlotSaveBlockIntoCounters(u32 slotIndex, u32 startLives, SlotSaveBlock *block);
u32 TryResetAndWriteSlotSaveBlock(u32 slotIndex, SlotSaveBlock *block);
u32 TryWriteMarkedSlotSaveBlock(u32 slotIndex, SlotSaveBlock *block);
s32 StoreIndexAndReadSlotSaveBlock(u32 slotIndex, SlotSaveBlock *block);
void ResetSlotSaveBlock(SlotSaveBlock *block);
u32 TryResetAndWriteSlotIndexBlock(SlotIndexBlock *block);
u32 TryWriteMarkedSlotIndexBlock(SlotIndexBlock *block);
s32 ReadSlotIndexBlock(SlotIndexBlock *buffer);
void ResetSlotIndexBlock(SlotIndexBlock *block);
u32 TryResetAndWriteMarkedSlotIndex(void);
u32 TryResetAndWriteSlotAndValueBlocks(void);
void ClearSaveCache(void);
void NopAfterLoadFonts(void);
Process *CreateObjectOrNullIfEndRequested(u32 objectId, u32 objectArgument, u32 category);
Process *CreateChildOrNullIfEndRequested(u16 objectId, Process *parentProcess, u32 creationParam, u32 category);
void RequestSaveResetSceneAndClearFlag(u32 objectArgument);
void DisableEachBank(void);
