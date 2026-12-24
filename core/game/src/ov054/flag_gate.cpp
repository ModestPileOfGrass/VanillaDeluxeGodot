#include "ov054/flag_gate.h"
#include "main/smoothed_value.h"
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
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/connection_callback_queue.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "func_step.h"

// Values of mState in AdvanceWriteFlagSequence.
#define FLAG_GATE_SEQUENCE_WAIT_START_SET 0
#define FLAG_GATE_SEQUENCE_SET_FLAGS 1
#define FLAG_GATE_SEQUENCE_WAIT_START_CLEARED 2
#define FLAG_GATE_SEQUENCE_CLEAR_FLAGS 3

FlagGateFn gFlagGateDefaultFuncEntry = &FlagGate::NopHandler;
FlagGateFn gWriteOnAllFlagsFuncEntry = &FlagGate::AdvanceWriteOnAllFlags;
FlagGateFn gWriteOnAnyFlagFuncEntry = &FlagGate::AdvanceWriteOnAnyFlag;
FlagGateFn gWriteRandomFlagFuncEntry = &FlagGate::AdvanceWriteRandomFlag;
FlagGateFn gWriteTimedFlagFuncEntry = &FlagGate::AdvanceWriteTimedFlag;
FlagGateFn gWriteOnPlayerConditionsFuncEntry = &FlagGate::AdvanceWriteOnPlayerConditions;
FlagGateFn gWriteFlagSequenceFuncEntry = &FlagGate::AdvanceWriteFlagSequence;

ProcessKindRecord gFlagGateRecord = {{CreateFlagGate, 0x14, 0x1b}, 0};
ProcessKindRecord gAllFlagsGateRecord = {{CreateAllFlagsGate, 0x89, 0x71}, 0};
ProcessKindRecord gAnyFlagGateRecord = {{CreateAnyFlagGate, 0x8a, 0x72}, 0};
ProcessKindRecord gRandomFlagGateRecord = {{CreateRandomFlagGate, 0x8b, 0x73}, 0};
ProcessKindRecord gTimedFlagGateRecord = {{CreateTimedFlagGate, 0x8c, 0x74}, 0};
ProcessKindRecord gPlayerConditionGateRecord = {{CreatePlayerConditionGate, 0x8d, 0x75}, 0};
ProcessKindRecord gFlagSequenceGateRecord = {{CreateFlagSequenceGate, 0x8e, 0x76}, 0};

const u16 gRequiredPowers[6] = {0, 1, 2, 3, 4, 5};

static inline BOOL IsTimerSetForSlot(s16 *timers, s32 slot) {
    return timers[slot] != 0;
}

Process *CreateFlagGate(void) {
    return new FlagGate;
}

Process *CreateAllFlagsGate(void) {
    return new AllFlagsGate;
}

Process *CreateAnyFlagGate(void) {
    return new AnyFlagGate;
}

Process *CreateRandomFlagGate(void) {
    return new RandomFlagGate;
}

Process *CreateTimedFlagGate(void) {
    return new TimedFlagGate;
}

Process *CreatePlayerConditionGate(void) {
    return new PlayerConditionGate;
}

Process *CreateFlagSequenceGate(void) {
    return new FlagSequenceGate;
}

BOOL FlagGate::SetCurrentFunc(FlagGateFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void FlagGate::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gFlagGateDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL FlagGate::NopHandler() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    }
    return TRUE;
}

BOOL FlagGate::AdvanceWriteOnAllFlags() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        u32 repeatMode = (mParameter >> 4) & 0xf;
        u64 maskedFlags = mFlagMask & gFlags;
        if (maskedFlags == mFlagMask) {
            if (mPrevMaskedFlags != maskedFlags) {
                mPrevMaskedFlags = maskedFlags;
                if ((mParameter & 1) != 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 0, 0, 0);
                } else {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 1, 0, 0);
                }
                if (repeatMode == 0) {
                    this->RequestEnd();
                }
            }
        } else {
            if (repeatMode == 2) {
                if (mPrevMaskedFlags != maskedFlags) {
                    if ((mParameter & 1) != 0) {
                        WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 1, 0, 0);
                    } else {
                        WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 0, 0, 0);
                    }
                }
            }
            mPrevMaskedFlags = maskedFlags;
        }
    }
    return TRUE;
}

BOOL FlagGate::AdvanceWriteOnAnyFlag() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        u32 repeatMode = (mParameter >> 4) & 0xf;
        u64 maskedFlags = mFlagMask & gFlags;
        if (maskedFlags != 0) {
            if (mPrevMaskedFlags != maskedFlags) {
                mPrevMaskedFlags = maskedFlags;
                if ((mParameter & 1) != 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 0, 0, 0);
                } else {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 1, 0, 0);
                }
                if (repeatMode == 0) {
                    this->RequestEnd();
                }
            }
        } else {
            if (repeatMode == 2) {
                if (mPrevMaskedFlags != maskedFlags) {
                    if ((mParameter & 1) != 0) {
                        WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 1, 0, 0);
                    } else {
                        WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 0, 0, 0);
                    }
                }
            }
            mPrevMaskedFlags = maskedFlags;
        }
    }
    return TRUE;
}

BOOL FlagGate::AdvanceWriteRandomFlag() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        u64 maskedFlags = mFlagMask & gFlags;
        u32 repeatMode = (mParameter >> 4) & 0xf;
        if ((gFlags & ((u64) 1 << mOutputFlagIndex)) != 0) {
            if (mPrevMaskedFlags != maskedFlags) {
                mPrevMaskedFlags = maskedFlags;
                u32 randomIndex = (AdvanceRandomAndSetCallerWrapper() >> 16) & 3;
                u8 i;
                u8 chosenFlag;
                u8 candidateFlags[4];
                u8 randomCandidate = mFirstChoiceFlag;
                candidateFlags[0] = randomCandidate;
                u8 secondChoiceFlag = mSecondChoiceFlag;
                candidateFlags[1] = secondChoiceFlag;
                u8 thirdChoiceFlag = mThirdChoiceFlag;
                candidateFlags[2] = thirdChoiceFlag;
                u8 fourthChoiceFlag = mFourthChoiceFlag;
                candidateFlags[3] = fourthChoiceFlag;
                for (i = 0; i < 4; i++) {
                    if (candidateFlags[i] != 0xff) {
                        chosenFlag = candidateFlags[i];
                    }
                }
                if (randomIndex == 1) {
                    randomCandidate = secondChoiceFlag;
                } else if (randomIndex == 2) {
                    randomCandidate = thirdChoiceFlag;
                } else if (randomIndex == 3) {
                    randomCandidate = fourthChoiceFlag;
                }
                if (randomCandidate != 0xff) {
                    chosenFlag = randomCandidate;
                }
                if ((mParameter & 1) != 0) {
                    WriteFlagAndFlagTimer(chosenFlag, 0, 0, 0, 0);
                } else {
                    WriteFlagAndFlagTimer(chosenFlag, 0, 1, 0, 0);
                }
                if (repeatMode == 0) {
                    this->RequestEnd();
                }
            }
        } else {
            mPrevMaskedFlags = maskedFlags;
        }
    }
    return TRUE;
}

BOOL FlagGate::AdvanceWriteTimedFlag() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        u64 maskedFlags = mFlagMask & gFlags;
        u32 repeatMode = (mParameter >> 4) & 0xf;
        u8 isTimedMode = mUnk_416b ^ 1;
        u8 conditionCount = 0;
        if (mIsWatchedFlagInverted == 0) {
            if ((gFlags & ((u64) 1 << mWatchedFlagIndex)) != 0) {
                conditionCount++;
            }
        } else {
            if ((gFlags & ((u64) 1 << mWatchedFlagIndex)) == 0) {
                conditionCount++;
            }
        }
        if (conditionCount != 0) {
            if (mPrevMaskedFlags != maskedFlags) {
                mPrevMaskedFlags = maskedFlags;
                if ((mParameter & 1) != 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, (u8) mFlagTimerValue, 0, isTimedMode, 0);
                } else {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, (u8) mFlagTimerValue, 1, isTimedMode, 0);
                }
                if (repeatMode == 0) {
                    this->RequestEnd();
                }
            }
        } else {
            if (repeatMode == 2) {
                if (mPrevMaskedFlags != maskedFlags) {
                    if ((mParameter & 1) != 0) {
                        WriteFlagAndFlagTimer(mOutputFlagIndex, (u8) mFlagTimerValue, 1, isTimedMode, 0);
                    } else {
                        WriteFlagAndFlagTimer(mOutputFlagIndex, (u8) mFlagTimerValue, 0, isTimedMode, 0);
                    }
                }
            }
            mPrevMaskedFlags = maskedFlags;
        }
    }
    return TRUE;
}

BOOL FlagGate::IsEveryEntryInZoneFlagged() {
    s32 zoneRect[4];
    ObjectEntry *entry = gCourseTables[6].mObjectEntries;
    u8 *entryFlag = gEntryFlagTable;
    FindZoneRectById(mEntryZoneId, zoneRect);
    s32 rectRight = zoneRect[0] + zoneRect[2];
    s32 rectBottom = zoneRect[1] - zoneRect[3];
    for (; entry->mKindIndex != OBJECT_ENTRY_KIND_INDEX_LIST_END; entry++, entryFlag++) {
        s32 entryColumn = entry->mTileX << 16;
        s32 entryRow = -(entry->mTileY << 16);
        if ((gKindIndexRows[entry->mKindIndex].mFlags & 0x2000) == 0 && zoneRect[0] <= entryColumn &&
            entryColumn <= rectRight && zoneRect[1] >= entryRow && entryRow >= rectBottom) {
            if ((*entryFlag & 8) == 0) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOL FlagGate::AdvanceWriteOnPlayerConditions() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        u8 conditionBits = 0;
        if (mPositionZoneId == 0xff) {
            conditionBits |= 1;
        } else {
            s32 zoneRect[4];
            u8 playerSlot;
            SlotPlayer *slotPlayer;
            SlotPlayer *secondSlotPlayer;
            Vector *slotPlayerPos;
            Vector *secondSlotPlayerPos;
            // PORT: the last castle has a gate with a zone that does not exist. The original then works with what the object
            // before it in the list has left on the stack. Read from it: the numbers for each kind that was met there.
            if (FindZoneRectById(mPositionZoneId, zoneRect) == NULL) {
                const ObjectLink *before = mLinks.mFirstPriorityLink.mPrevLink;
                const s32 kind = before != NULL && before->mOwner != NULL ? before->mOwner->mKindNumber : 0;
                static const s32 left[4][5] = {{65, 0x140000, 0x910000, 0x20391e8, 0x21b24bc},  // from the start of the level
                                               {80, 0x20391e8, 0x110000, 0x110000, 0x21b08bc},
                                               {103, 0x20391e8, 0x200000, 0x120000, 0x21b08bc},
                                               {104, 0x110000, 0, 0x21b5fd0, 0x21b08bc}};
                s32 i = 0;
                while (i < 4 && left[i][0] != kind) i++;
                if (i == 4) i = 0;  // GUESS: kinds that were never seen before it
                for (s32 k = 0; k < 4; k++) zoneRect[k] = left[i][1 + k];
            }
            s32 rectRight = zoneRect[0] + zoneRect[2];
            s32 rectBottom = zoneRect[1] - zoneRect[3];
            if (mPlayerSlotPlusOne != 0) {
                playerSlot = mPlayerSlotPlusOne - 1;
                if (GetSlotCount() == 2) {
                    slotPlayer = GetObjectBySlot(0);
                    secondSlotPlayer = GetObjectBySlot(1);
                    if (playerSlot == slotPlayer->mOwnerSlot || playerSlot == secondSlotPlayer->mOwnerSlot) {
                        if (playerSlot == secondSlotPlayer->mOwnerSlot) {
                            slotPlayer = secondSlotPlayer;
                        }
                        slotPlayerPos = &slotPlayer->mPos;
                        if (zoneRect[0] <= slotPlayerPos->x && slotPlayerPos->x <= rectRight &&
                            zoneRect[1] >= slotPlayerPos->y && slotPlayerPos->y >= rectBottom) {
                            conditionBits |= 1;
                        }
                    }
                } else {
                    slotPlayer = GetCurrentSlotObject();
                    if (playerSlot == slotPlayer->mOwnerSlot) {
                        slotPlayerPos = &slotPlayer->mPos;
                        if (zoneRect[0] <= slotPlayerPos->x && slotPlayerPos->x <= rectRight &&
                            zoneRect[1] >= slotPlayerPos->y && slotPlayerPos->y >= rectBottom) {
                            conditionBits |= 1;
                        }
                    }
                }
            } else {
                if (GetSlotCount() == 2) {
                    slotPlayer = GetObjectBySlot(0);
                    secondSlotPlayer = GetObjectBySlot(1);
                    slotPlayerPos = &slotPlayer->mPos;
                    secondSlotPlayerPos = &secondSlotPlayer->mPos;
                    if (zoneRect[0] <= slotPlayerPos->x && slotPlayerPos->x <= rectRight &&
                        zoneRect[1] >= slotPlayerPos->y && slotPlayerPos->y >= rectBottom) {
                        conditionBits |= 1;
                    }
                    if (zoneRect[0] <= secondSlotPlayerPos->x && secondSlotPlayerPos->x <= rectRight &&
                        zoneRect[1] >= secondSlotPlayerPos->y && secondSlotPlayerPos->y >= rectBottom) {
                        conditionBits |= 1;
                    }
                } else {
                    slotPlayer = GetCurrentSlotObject();
                    slotPlayerPos = &slotPlayer->mPos;
                    if (zoneRect[0] <= slotPlayerPos->x && slotPlayerPos->x <= rectRight &&
                        zoneRect[1] >= slotPlayerPos->y && slotPlayerPos->y >= rectBottom) {
                        conditionBits |= 1;
                    }
                }
            }
        }
        if (mEntryZoneId == 0xff) {
            conditionBits |= 2;
        } else if (IsEveryEntryInZoneFlagged() != 0) {
            conditionBits |= 2;
        }
        if (mPowerCondition == 0) {
            conditionBits |= 4;
        } else {
            if (mPlayerSlotPlusOne != 0) {
                u8 playerSlot = mPlayerSlotPlusOne - 1;
                if (GetSlotCount() == 2) {
                    SlotPlayer *slotPlayer = GetObjectBySlot(0);
                    SlotPlayer *secondSlotPlayer = GetObjectBySlot(1);
                    if (playerSlot == slotPlayer->mOwnerSlot || playerSlot == secondSlotPlayer->mOwnerSlot) {
                        if (playerSlot == secondSlotPlayer->mOwnerSlot) {
                            slotPlayer = secondSlotPlayer;
                        }
                        u16 requiredPower = gRequiredPowers[mPowerCondition - 1];
                        if (requiredPower == slotPlayer->mPower) {
                            conditionBits |= 4;
                        }
                    }
                } else {
                    SlotPlayer *slotPlayer = GetCurrentSlotObject();
                    if (mPowerCondition >= 7) {
                        if (IsTimerSetForSlot(gInvincibleTimers, slotPlayer->mOwnerSlot)) {
                            conditionBits |= 4;
                        }
                    } else if (playerSlot == slotPlayer->mOwnerSlot) {
                        u16 requiredPower = gRequiredPowers[mPowerCondition - 1];
                        if (requiredPower == slotPlayer->mPower) {
                            conditionBits |= 4;
                        }
                    }
                }
            } else {
                if (GetSlotCount() == 2) {
                    SlotPlayer *slotPlayer = GetObjectBySlot(0);
                    SlotPlayer *secondSlotPlayer = GetObjectBySlot(1);
                    u16 requiredPower = gRequiredPowers[mPowerCondition - 1];
                    if (requiredPower == slotPlayer->mPower) {
                        conditionBits |= 4;
                    }
                    if (requiredPower == secondSlotPlayer->mPower) {
                        conditionBits |= 4;
                    }
                } else {
                    SlotPlayer *slotPlayer = GetCurrentSlotObject();
                    if (mPowerCondition >= 7) {
                        if (IsTimerSetForSlot(gInvincibleTimers, slotPlayer->mOwnerSlot)) {
                            conditionBits |= 4;
                        }
                    } else {
                        u16 requiredPower = gRequiredPowers[mPowerCondition - 1];
                        if (requiredPower == slotPlayer->mPower) {
                            conditionBits |= 4;
                        }
                    }
                }
            }
        }
        if (mContactCondition == 0) {
            conditionBits |= 8;
        } else {
            if (mPlayerSlotPlusOne != 0) {
                u8 playerSlot = mPlayerSlotPlusOne - 1;
                if (GetSlotCount() == 2) {
                    SlotPlayer *slotPlayer = GetObjectBySlot(0);
                    SlotPlayer *secondSlotPlayer = GetObjectBySlot(1);
                    if (playerSlot == slotPlayer->mOwnerSlot || playerSlot == secondSlotPlayer->mOwnerSlot) {
                        if (playerSlot == secondSlotPlayer->mOwnerSlot) {
                            slotPlayer = secondSlotPlayer;
                        }
                        u8 contactCondition = mContactCondition;
                        if (contactCondition == 1) {
                            if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                                conditionBits |= 8;
                            }
                        }
                        if (contactCondition == 2) {
                            if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                                conditionBits |= 8;
                            }
                        } else if (contactCondition == 3) {
                            if ((slotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
                                conditionBits |= 8;
                            }
                        }
                    }
                } else {
                    SlotPlayer *slotPlayer = GetCurrentSlotObject();
                    if (playerSlot == slotPlayer->mOwnerSlot) {
                        u8 contactCondition = mContactCondition;
                        if (contactCondition == 1) {
                            if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                                conditionBits |= 8;
                            }
                        }
                        if (contactCondition == 2) {
                            if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                                conditionBits |= 8;
                            }
                        } else if (contactCondition == 3) {
                            if ((slotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
                                conditionBits |= 8;
                            }
                        }
                    }
                }
            } else {
                if (GetSlotCount() == 2) {
                    SlotPlayer *slotPlayer = GetObjectBySlot(0);
                    SlotPlayer *secondSlotPlayer = GetObjectBySlot(1);
                    u8 contactCondition = mContactCondition;
                    if (contactCondition == 1) {
                        if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                            conditionBits |= 8;
                        }
                        if ((secondSlotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                            conditionBits |= 8;
                        }
                    } else if (contactCondition == 2) {
                        if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                            conditionBits |= 8;
                        }
                        if ((secondSlotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                            conditionBits |= 8;
                        }
                    } else if (contactCondition == 3) {
                        if ((slotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
                            conditionBits |= 8;
                        }
                        if ((secondSlotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
                            conditionBits |= 8;
                        }
                    }
                } else {
                    SlotPlayer *slotPlayer = GetCurrentSlotObject();
                    u8 contactCondition = mContactCondition;
                    if (contactCondition == 1) {
                        if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                            conditionBits |= 8;
                        }
                    }
                    if (contactCondition == 2) {
                        if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                            conditionBits |= 8;
                        }
                    } else if (contactCondition == 3) {
                        if ((slotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
                            conditionBits |= 8;
                        }
                    }
                }
            }
        }
        u64 maskedFlags = mFlagMask & gFlags;
        u8 writeCount = 0;
        u32 repeatMode = (mParameter >> 4) & 0xf;
        if (conditionBits == 0xf) {
            if ((mParameter & 1) != 0) {
                if (maskedFlags != 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 0, 0, 0);
                    writeCount++;
                }
            } else {
                if (maskedFlags == 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 1, 0, 0);
                    writeCount++;
                }
            }
            if (repeatMode == 0 && writeCount != 0) {
                this->RequestEnd();
            }
        } else if (repeatMode == 2) {
            if ((mParameter & 1) != 0) {
                if (maskedFlags == 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 1, 0, 0);
                }
            } else {
                if (maskedFlags != 0) {
                    WriteFlagAndFlagTimer(mOutputFlagIndex, 0, 0, 0, 0);
                }
            }
        }
    }
    return TRUE;
}

BOOL FlagGate::AdvanceWriteFlagSequence() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mState = FLAG_GATE_SEQUENCE_WAIT_START_SET;
    } else if (step != FUNC_STEP_EXIT) {
        if (mWriteTimer != 0) {
            mWriteTimer -= 1;
        }
        if (mState == FLAG_GATE_SEQUENCE_WAIT_START_SET) {
            if ((gFlags & ((u64) 1 << mStartFlagIndex)) != 0) {
                mState = FLAG_GATE_SEQUENCE_SET_FLAGS;
                mWriteTimer = mPeriodFrameCounts;
                mNextFlagIndex = mStartFlagIndex + 1;
            }
        } else if (mState == FLAG_GATE_SEQUENCE_SET_FLAGS) {
            if (mWriteTimer == 0) {
                mWriteTimer = mPeriodFrameCounts;
                WriteFlagAndFlagTimer(mNextFlagIndex, 0, 1, 0, 0);
                mNextFlagIndex = mNextFlagIndex + 1;
                if (mNextFlagIndex > mOutputFlagIndex) {
                    if (mIsRepeating != 0) {
                        mState = FLAG_GATE_SEQUENCE_WAIT_START_CLEARED;
                    } else {
                        this->RequestEnd();
                    }
                }
            }
        } else if (mState == FLAG_GATE_SEQUENCE_WAIT_START_CLEARED) {
            if ((gFlags & ((u64) 1 << mStartFlagIndex)) == 0) {
                mState = FLAG_GATE_SEQUENCE_CLEAR_FLAGS;
                mWriteTimer = mPeriodFrameCounts;
                mNextFlagIndex = mStartFlagIndex + 1;
            }
        } else {
            if (mWriteTimer == 0) {
                mWriteTimer = mPeriodFrameCounts;
                WriteFlagAndFlagTimer(mNextFlagIndex, 0, 0, 0, 0);
                mNextFlagIndex = mNextFlagIndex + 1;
                if (mNextFlagIndex > mOutputFlagIndex) {
                    mState = FLAG_GATE_SEQUENCE_WAIT_START_SET;
                }
            }
        }
    }
    return TRUE;
}

s32 FlagGate::TryInitOnCreate() {
    u16 kindNumber = mKindNumber;
    mParameter = mCreationParam;
    mFlagMask = 0;
    mPrevMaskedFlags = 0;
    mOutputFlagIndex = gCreationFlagHandles.mFlagHandleBytes[0] - 1;
    mPendingReactions = 1;
    if (kindNumber == 0x89) {
        if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
            mFlagMask |= (u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[1] - 1);
        }
        u8 flagHandle24 = mParameter >> 24;
        if (flagHandle24 != 0) {
            mFlagMask |= (u64) 1 << (flagHandle24 - 1);
        }
        u8 flagHandle16 = mParameter >> 16;
        if (flagHandle16 != 0) {
            mFlagMask |= (u64) 1 << (flagHandle16 - 1);
        }
        u8 flagHandle8 = mParameter >> 8;
        if (flagHandle8 != 0) {
            mFlagMask |= (u64) 1 << (flagHandle8 - 1);
        }
        SetCurrentFunc(&gWriteOnAllFlagsFuncEntry);
    } else if (kindNumber == 0x8a) {
        if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
            mFlagMask |= (u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[1] - 1);
        }
        u8 flagHandle24 = mParameter >> 24;
        if (flagHandle24 != 0) {
            mFlagMask |= (u64) 1 << (flagHandle24 - 1);
        }
        u8 flagHandle16 = mParameter >> 16;
        if (flagHandle16 != 0) {
            mFlagMask |= (u64) 1 << (flagHandle16 - 1);
        }
        u8 flagHandle8 = mParameter >> 8;
        if (flagHandle8 != 0) {
            mFlagMask |= (u64) 1 << (flagHandle8 - 1);
        }
        SetCurrentFunc(&gWriteOnAnyFlagFuncEntry);
    } else if (kindNumber == 0x8b) {
        mFirstChoiceFlag = mSecondChoiceFlag = mThirdChoiceFlag = mFourthChoiceFlag = 0xff;
        if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
            mFirstChoiceFlag = gCreationFlagHandles.mFlagHandleBytes[1] - 1;
        }
        u8 flagHandle24 = mParameter >> 24;
        if (flagHandle24 != 0) {
            mSecondChoiceFlag = flagHandle24 - 1;
        }
        u8 flagHandle16 = mParameter >> 16;
        if (flagHandle16 != 0) {
            mThirdChoiceFlag = flagHandle16 - 1;
        }
        u8 flagHandle8 = mParameter >> 8;
        if (flagHandle8 != 0) {
            mFourthChoiceFlag = flagHandle8 - 1;
        }
        mFlagMask |= (u64) 1 << mOutputFlagIndex;
        SetCurrentFunc(&gWriteRandomFlagFuncEntry);
    } else if (kindNumber == 0x8c) {
        mFlagTimerValue = (u8) (mParameter >> 24);
        mIsWatchedFlagInverted = (mParameter >> 16) & 0xf;
        mUnk_416b = (mParameter >> 20) & 0xf;
        mWatchedFlagIndex = gCreationFlagHandles.mFlagHandleBytes[1] - 1;
        mFlagMask |= (u64) 1 << mWatchedFlagIndex;
        SetCurrentFunc(&gWriteTimedFlagFuncEntry);
    } else if (kindNumber == 0x8d) {
        mPlayerSlotPlusOne = gCreationFlagHandles.mFlagHandleBytes[1];
        mPositionZoneId = mParameter >> 24;
        mEntryZoneId = mParameter >> 16;
        mPowerCondition = (mParameter >> 12) & 0xf;
        mContactCondition = (mParameter >> 8) & 0xf;
        mFlagMask |= (u64) 1 << mOutputFlagIndex;
        SetCurrentFunc(&gWriteOnPlayerConditionsFuncEntry);
    } else if (kindNumber == 0x8e) {
        mStartFlagIndex = gCreationFlagHandles.mFlagHandleBytes[1] - 1;
        mPeriodTens = mParameter >> 24;
        mNextFlagIndex = mStartFlagIndex;
        mIsRepeating = (mParameter >> 4) & 0xf;
        mPeriodFrameCounts = mPeriodTens * 10;
        SetCurrentFunc(&gWriteFlagSequenceFuncEntry);
    } else {
        u32 parameter = mParameter;
        s32 flagTimerValue = 0;
        BOOL setFlag = FALSE;
        if ((parameter & 1) == 0) {
            if ((parameter & 0x10) != 0) {
                setFlag = TRUE;
                flagTimerValue = (u8) (mCreationParam >> 24);
            }
            if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
                WriteFlagAndFlagTimer((gCreationFlagHandles.mFlagHandleBytes[0] - 1), flagTimerValue, setFlag, 0, 0);
            }
            if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
                WriteFlagAndFlagTimer((gCreationFlagHandles.mFlagHandleBytes[1] - 1), flagTimerValue, setFlag, 0, 0);
            }
        }
        this->RequestEnd();
    }
    return 1;
}

void FlagGate::RequestEndIfNoPlayerInZone() {
    if (GetSlotCount() == 1) {
        SlotPlayer *slotPlayer = GetObjectBySlot(gOwnParticipantIndex);
        if (slotPlayer->mContainingRectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(0);
    } else {
        u8 firstRectId = GetObjectBySlot(0)->mContainingRectId;
        u8 secondRectId = GetObjectBySlot(1)->mContainingRectId;
        if (firstRectId == mContainingRectId) {
            return;
        }
        if (secondRectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(0);
    }
}

BOOL FlagGate::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfNoPlayerInZone();
    return TRUE;
}

void FlagGate::NotifyEndRequested() {}

s32 FlagGate::Release() {
    return 1;
}
