#include "main/save_blocks.h"
#include "main/second_startup_screen.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/screen_transition.h"
#include "main/archive_slots.h"
#include "main/sound_requests.h"
#include "main/slot_players.h"
#include "parent_start_and_heap_forwarding.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"

void ClearSaveCache(void) {
    MI_CpuFill8(&gSaveCache, 0, sizeof(gSaveCache));
}

u32 TryResetAndWriteSlotAndValueBlocks(void) {
    s32 i;
    u32 result = 0;

    for (i = 0; i < 3; i++) {
        result |= TryResetAndWriteSlotSaveBlock(i, &gSaveCache);
    }
    ResetValueTableBlock(&gSaveCache.mValueTableBlock);
    return result | TryWriteValueTableBlock(&gSaveCache.mValueTableBlock);
}

u32 TryResetAndWriteMarkedSlotIndex(void) {
    ResetSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
    return TryWriteMarkedSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
}

void ResetSlotIndexBlock(SlotIndexBlock *block) {
    MI_CpuFill8(block, 0, sizeof(*block));
    block->mVersionTag = SLOT_INDEX_BLOCK_VERSION_TAG;
    block->mButtonLayout = 1;
}

s32 ReadSlotIndexBlock(SlotIndexBlock *buffer) {
    return ReadBackupBlockWithFallback((u8 *) buffer, 20, 17);
}

u32 TryWriteMarkedSlotIndexBlock(SlotIndexBlock *block) {
    block->mWrittenBits |= 1;
    return WriteBackupBlockToBothHalves((u8 *) block, 20, 17) == 0;
}

u32 TryResetAndWriteSlotIndexBlock(SlotIndexBlock *block) {
    ResetSlotIndexBlock(block);
    return WriteBackupBlockToBothHalves((u8 *) block, 20, 17) == 0;
}

void ResetSlotSaveBlock(SlotSaveBlock *block) {
    s32 i;

    MI_CpuFill8(block, 0, sizeof(*block));
    block->mVersionTag = SLOT_SAVE_PROGRESS_VERSION_TAG;
    block->mLivesRemaining = SLOT_SAVE_PROGRESS_RESET_LIVES_REMAINING;
    for (i = 0; i < 8; i++) {
        block->mFirstEntryFlags.mFlagsByEntry[i][0] = 0xd0;
        block->mSecondEntryFlags.mFlagsByEntry[i][0] = 0xd0;
    }
}

s32 StoreIndexAndReadSlotSaveBlock(u32 slotIndex, SlotSaveBlock *block) {
    gSaveCache.mSlotIndexBlock.mSlotIndex = slotIndex;
    return ReadBackupBlockWithFallback((u8 *) block, 584, slotIndex * 5 + 2);
}

u32 TryWriteMarkedSlotSaveBlock(u32 slotIndex, SlotSaveBlock *block) {
    block->mWrittenBits |= 1;
    return WriteBackupBlockToBothHalves((u8 *) block, 584, slotIndex * 5 + 2) == 0;
}

u32 TryResetAndWriteSlotSaveBlock(u32 slotIndex, SlotSaveBlock *block) {
    ResetSlotSaveBlock(block);
    return WriteBackupBlockToBothHalves((u8 *) block, 584, slotIndex * 5 + 2) == 0;
}

u32 TryReadSlotSaveBlockIntoCounters(u32 slotIndex, u32 startLives, SlotSaveBlock *block) {
    u32 readResult = StoreIndexAndReadSlotSaveBlock(slotIndex, block);
    if (readResult != 0) {
        if (readResult - 2 <= 1) {
            RequestSaveResetSceneAndClearFlag((0x100 << slotIndex) | 5);
        } else {
            RequestSaveResetSceneAndClearFlag(6);
        }
        return 0;
    }
    gSaveCache.mSlotIndexBlock.mSlotIndex = slotIndex;
    if (startLives != 0) {
        gSaveCache.mLivesRemaining = startLives;
        gSaveCache.mPower = 0;
    }
    ResetSlotsAndRememberedState();
    SetLivesRemaining(0, gSaveCache.mLivesRemaining);
    SetCoinCount(0, gSaveCache.mCoinCount);
    SetScore(0, gSaveCache.mScore);
    SetSlotPower(0, gSaveCache.mPower);
    SetSlotStoredPower(0, gSaveCache.mUnk_5c);
    return 1;
}

void CopyGameCountersToCache(void) {
    gSaveCache.mLivesRemaining = GetSlotLivesRemaining(0);
    gSaveCache.mCoinCount = GetCoinCount(0);
    gSaveCache.mScore = GetScore(0);
    gSaveCache.mPower = GetSlotPower(0);
    gSaveCache.mUnk_5c = GetSlotStoredPower(0);
}

u32 TryWriteMarkedSlotSaveBlockWrapper(u32 slotIndex, SlotSaveBlock *block) {
    return TryWriteMarkedSlotSaveBlock(slotIndex, block);
}

u32 TryClearPositionsAndWriteSlot(u32 slotIndex, SlotSaveBlock *block) {
    gSaveCache.mWorldIndex = 0;
    gSaveCache.mLastWorldIndex = 0;
    gSaveCache.mCourseIndex = 0;
    gSaveCache.mLastCourseIndex = 0;
    return TryWriteMarkedSlotSaveBlockWrapper(slotIndex, block);
}

void NopSlotSaveBlock(u32 slotIndex, SlotSaveBlock *slotSaveBlock) {}

void RefreshSlotSummaries(SlotSummary *summaries) {
    SlotSaveBlock savedCache = gSaveCache;
    s32 i;

    for (i = 0; i < 3; i++, summaries++) {
        if (TryReadSlotSaveBlockIntoCounters(i, 0, &gSaveCache) != 0) {
            summaries->mStatusBits = 0;
            if (gSaveCache.mWrittenBits & 1) {
                summaries->mStatusBits |= SLOT_SUMMARY_FLAG_WRITTEN;
            }
            if (gSaveCache.mProgressFlags & PROGRESS_FLAG_CHOICE_STARTED) {
                summaries->mStatusBits |= SLOT_SUMMARY_FLAG_CHOICE_STARTED;
            }
            if (gSaveCache.mProgressFlags & PROGRESS_FLAG_FIRST_NODES_HIGH_SET) {
                summaries->mStatusBits |= SLOT_SUMMARY_FLAG_FIRST_NODES_HIGH_SET;
            }
            if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_SECOND_TOTAL_REACHED) &&
                (gSaveCache.mProgressFlags & PROGRESS_FLAG_SECOND_PATHS_HIGH_SET) &&
                (gSaveCache.mProgressFlags & PROGRESS_FLAG_FIRST_KIND_HIGH_SET) &&
                (gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_FIRST) &&
                (gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_SECOND) &&
                (gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_THIRD) &&
                (gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_FOURTH)) {
                summaries->mStatusBits |= SLOT_SUMMARY_FLAG_TOTAL_PATHS_BLOCKS_SET;
            }
            summaries->mLivesRemaining = gSaveCache.mLivesRemaining;
            summaries->mCoinCount = gSaveCache.mCoinCount;
            summaries->mScore = gSaveCache.mScore;
            summaries->mTotalsDifference = ComputeTotalsDifference();
            summaries->mWorldIndex = gSaveCache.mWorldIndex;
        } else {
            summaries->mStatusBits = 1;
            summaries->mLivesRemaining = 0;
            summaries->mCoinCount = 0;
            summaries->mScore = 0;
            summaries->mTotalsDifference = 0;
        }
    }
    gSaveCache.SlotSaveProgress::operator=(savedCache);
    gSaveCache.mStaffrollEntryFlags = savedCache.mStaffrollEntryFlags;
    gSaveCache.mUnk_54 = savedCache.mUnk_54;
    gSaveCache.mUnk_58 = savedCache.mUnk_58;
    gSaveCache.mUnk_5c = savedCache.mUnk_5c;
    gSaveCache.mUnk_5d = savedCache.mUnk_5d;
    gSaveCache.mUnk_5e = savedCache.mUnk_5e;
    gSaveCache.mUnk_5f = savedCache.mUnk_5f;
    gSaveCache.mWorldFlags = savedCache.mWorldFlags;
    gSaveCache.mFirstEntryFlags = savedCache.mFirstEntryFlags;
    gSaveCache.mSecondEntryFlags = savedCache.mSecondEntryFlags;
    gSaveCache.mRoamingEntries = savedCache.mRoamingEntries;
}

void CombineCourseLowBits(u32 worldIndex, u32 courseIndex, u32 bits) {
    gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][courseIndex] |= bits & 7;
}

u8 GetCourseLowBits(u32 worldIndex, u8 courseIndex) {
    return gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][courseIndex] & 7;
}

u8 GetCurrentCourseLowBits(void) {
    return GetCourseLowBits(gSaveCache.mWorldIndex, gSaveCache.mCourseIndex);
}

u8 GetCurrentCourseLowBit(u32 bitIndex) {
    return GetCurrentCourseLowBits() & (1 << bitIndex);
}

s32 ComputeTotalsDifference(void) {
    s32 difference = gSaveCache.mFirstLowBitTotal - gSaveCache.mSecondTotal;
    if (difference < 0) {
        difference = 0;
    }
    return difference;
}

u32 IsNodeKindWorldFlagSet(void) {
    u32 flagMask = 0;

    if (gNodeKind == 13) {
        flagMask = 4;
    } else if (gNodeKind == 14) {
        flagMask = 8;
    } else if (gNodeKind == 21) {
        flagMask = 16;
    } else if (gNodeKind == 22) {
        flagMask = 32;
    }
    return (u16) (flagMask & gSaveCache.mWorldFlags.mWords[gSaveCache.mWorldIndex]) != 0;
}

void RemoveMatchingRoamingEntry(u8 kind) {
    u32 worldIndex = gSaveCache.mWorldIndex;
    u8 courseIndex = gSaveCache.mCourseIndex;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (courseIndex == gSaveCache.mRoamingEntries.mEntries[worldIndex][i][0] &&
            kind == gSaveCache.mRoamingEntries.mEntries[worldIndex][i][1]) {
            gSaveCache.mRoamingEntries.mEntries[worldIndex][i][0] = 0xff;
            return;
        }
    }
}

s32 GetObjectId9(s32 selectedIndex) {
    return 9;
}

u32 TryResetAndWriteMarkedValueTable(void) {
    ResetValueTableBlock(&gSaveCache.mValueTableBlock);
    gSaveCache.mValueTableBlock.mDefaultsPackedFlags |= VALUE_TABLE_BLOCK_FLAG_DEFAULTS_PACKED;
    return TryWriteValueTableBlock(&gSaveCache.mValueTableBlock);
}

void ResetValueTableBlock(ValueTableBlock *block) {
    MI_CpuFill8(block, 0, sizeof(*block));
    block->mVersionTag = VALUE_TABLE_BLOCK_VERSION_TAG;
}

s32 ReadValueTableBlock(ValueTableBlock *buffer) {
    return ReadBackupBlockWithFallback((u8 *) buffer, 244, 0);
}

u32 TryWriteValueTableBlock(ValueTableBlock *block) {
    return WriteBackupBlockToBothHalves((u8 *) block, 244, 0) == 0;
}

u32 UnpackTableValue(u32 tableIndex, s32 valueIndex) {
    u8 *bytes = &gSaveCache.mValueTableBlock.mPackedValues[tableIndex][valueIndex * 20 / 8];
    u32 value = 0;

    if (valueIndex * 20 % 8) {
        value += bytes[0] >> 4;
        value += bytes[1] << 4;
        value += bytes[2] << 12;
    } else {
        value += bytes[0];
        value += bytes[1] << 8;
        value += (bytes[2] & 15) << 16;
    }
    return value;
}

void PackTableValue(u32 tableIndex, s32 valueIndex, u32 value) {
    u8 *bytes = &gSaveCache.mValueTableBlock.mPackedValues[tableIndex][valueIndex * 20 / 8];

    if (valueIndex * 20 % 8) {
        bytes[0] = (bytes[0] & ~0xf0) | ((value & 0xf) << 4);
        bytes[1] = (value & 0xff0) >> 4;
        bytes[2] = (value & 0xff000) >> 12;
    } else {
        bytes[0] = value;
        bytes[1] = (value & 0xff00) >> 8;
        bytes[2] = (bytes[2] & ~0xf) | ((value & 0xf0000) >> 16);
    }
}

void ResetCourseFrameCounters(void) {
    gCourseSceneFrames = 0;
    gCourseFrames = 0;
}

void NopAfterMainHeapCreate(void) {}

void LoadBuildtimeText(void) {
    ReadFileByPathToBuffer((const u8 *) "/BUILDTIME", &gBuildtimeText, 32);
}

void ResetSoundStateSeqCountAndGroupId(void) {
    ResetSoundState();
    ClearUnreadSoundWord();
    SetThreePlayersPlayableSeqCount(1);
    gCurrentGroupId = 57;
}

void ResetSoundState(void) {
    gUnreadClearedBySoundReset = 0;
    gRememberedSeqId = -1;
    gIsSlotSeqLoaded = 0;
    gIsSlotSeqLoadPending = 1;
    gCurrentSeqId = -1;
    gSeqVariables[0] = 0;
    gTempoRatio = 0x100;
    gSeqVariables[1] = 0;
    gSeqVariables[2] = 0;
    gSeqVariables[3] = 0;
    gEndRequestedSoundId = -2;
    gSoundRequest = -2;
    gLastSoundRequest = -1;
    gSeqResumeTimer = 0;
    gIsSoundRequestSkippedForSlot[0] = 0;
    gIsSoundRequestSkippedForSlot[1] = 0;
    gForcedSeqStartCount = 0;
    gIsSeqResumeAllowed = 1;
}

s32 gCourseFrames;
s32 gCourseSceneFrames;
SaveCache gSaveCache;
