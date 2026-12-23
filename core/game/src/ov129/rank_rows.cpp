#include "ov129/multi_character.h"
#include "ov130/mgvs_sound_ids.h"
#include "types.h"
#include "ov127/floater.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov129/common.h"
#include "ov129/rank_rows.h"
#include "main/common.h"
#include "ov129/live_pool.h"
#include "ov129/entries_and_counters.h"
#include "autoload_3/scratch_matrix.h"
#include "main/connection_callback_queue.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/line_attachment.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "fixed_vector_math_2.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "fixed_vector_math_3.h"
#include "timing.h"

void RankRows::ResetAll() {
    ClearRowsAndHandler();
    for (s32 i = 0; i < 4; i++) {
        mRows[i].mDrawMode = 0;
        mRows[i].mGlyphBase = 0;
        mRows[i].mDrawArg = 0;
        mRows[i].mAlignment = 0;
    }
    mIsTimeMode = 0;
}

void RankRows::ClearRowsAndHandler() {
    for (s32 i = 0; i < 4; i++) {
        mRows[i].mUnk_14 = 0;
        mRows[i].mIsShown = 0;
        mRows[i].mValue = 0;
        mRows[i].mUnk_04 = 0;
        mRows[i].mUnk_08 = 0;
        mRows[i].mRank = 0;
        mRows[i].mHasSecondValue = 0;
        mRows[i].mSecondValue = 0;
    }
    mHandlerFunc = NULL;
    mIsRevealDone = 0;
    mIsAllTied = 0;
    mIsRankSet = 0;
    mBlinkFrames = 0;
}

void RankRows::AdvanceHandlerFunc() {
    if (mHandlerFunc != NULL) {
        (this->*mHandlerFunc)();
    }
}

void RankRows::DrawRows() {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (mRows[i].mIsShown == 0) {
            continue;
        }
        s32 column = mRows[i].mPosX;
        s32 line = mRows[i].mPosY;
        s32 drawMode = mRows[i].mDrawMode;
        s32 drawArg = mRows[i].mDrawArg;
        s8 alignment = mRows[i].mAlignment;
        s8 glyphBase = mRows[i].mGlyphBase;
        if (mIsAllTied == 1) {
            column -= 32;
        } else {
            DrawEntriesOnScreen(gRankEntries[mRows[i].mRank], column - 48, line, drawMode, drawArg);
        }
        DrawEntryByIndex(i, column, line, drawMode, -1);
        if (mIsTimeMode == 1) {
            s32 value = mRows[i].mValue;
            s32 seconds = value / 60;
            s32 hundredths = ((value % 60) * 100) / 60;
            if (mRows[i].mHasSecondValue != 0) {
                DrawSixDigitNumber(column + 64, line, mRows[i].mSecondValue, drawMode, drawArg, alignment, glyphBase);
                AddCenteredScreenOamEntry(1, column + 80, line, 536, 10, 1073741824, 0);
            } else {
                if (value == -1) {
                    DrawEntriesOnScreen(gMultiEntryLists[19], column + 46, line, drawMode, drawArg);
                } else {
                    DrawSixDigitNumber(column + 48, line, seconds, drawMode, drawArg, alignment, glyphBase);
                }
                DrawEntriesOnScreen(gMultiEntryLists[27], column + 56, line - 6, drawMode, drawArg);
                if (mRows[i].mValue == -1) {
                    DrawEntriesOnScreen(gMultiEntryLists[19], column + 70, line, drawMode, drawArg);
                } else {
                    if (hundredths < 10) {
                        DrawSixDigitNumber(column + 64, line, 0, drawMode, drawArg, alignment, glyphBase);
                    }
                    DrawSixDigitNumber(column + 72, line, hundredths, drawMode, drawArg, alignment, glyphBase);
                }
                DrawEntriesOnScreen(gMultiEntryLists[28], column + 80, line - 6, drawMode, drawArg);
            }
        } else {
            DrawNumberByDivision(column + 48, line, mRows[i].mValue, drawMode, drawArg, alignment, glyphBase);
        }
    }
}

void RankRows::EnableTimeMode() {
    mIsTimeMode = 1;
    SetRowGlyphBase(10, -1);
    SetRowAlignment(1, -1);
}

void RankRows::StartRanking() {
    mHandlerFunc = &RankRows::AdvanceRankAndPlaceRows;
}

const s32 gRankRowLayoutYByCount[10] = {0, 0, 0, 0, 0x54, 0x18, 0x48, 0x18, 0x44, 0x18};

void RankRows::SetRowValue(s32 playerIndex, s32 value) {
    mRows[playerIndex].mValue = value;
}

void RankRows::SetRowAlignment(s32 alignment, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mRows[i].mAlignment = alignment;
        }
    } else {
        mRows[playerIndex].mAlignment = alignment;
    }
}

void RankRows::SetRowGlyphBase(s32 glyphBase, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mRows[i].mGlyphBase = glyphBase;
        }
    } else {
        mRows[playerIndex].mGlyphBase = glyphBase;
    }
}

void RankRows::SetRowRank(s32 rank, s32 playerIndex) {
    mRows[playerIndex].mRank = rank;
    mIsRankSet = 1;
}

void RankRows::AdvanceRankAndPlaceRows() {
    s32 values[4];
    s32 ranks[4];
    s32 timeValues[4];
    BOOL hasDifferentRank;
    s32 unrankedCount;
    s32 tieCount;
    s32 presentParticipantCount;
    s32 i;
    s32 j;
    s32 lowestValue;
    s32 timeModeIndex;
    s32 unrankedSearchIndex;
    s32 rankCheckIndex;
    s32 nextRank;
    s32 rankedRowCount = 0;
    s32 placedRowCount;
    if (mIsTimeMode == 0) {
        s32 highestValue;
        for (i = 0; i < 4; i++) {
            if ((gParticipantFlags[i] & 2) != 0) {
                values[i] = GetCounterValueIfLive(i);
            } else {
                values[i] = 0;
            }
            if (mRows[i].mValue != 0) {
                values[i] = mRows[i].mValue;
            } else {
                mRows[i].mValue = values[i];
            }
            ranks[i] = -1;
        }

        nextRank = 0;
        rankedRowCount = 0;
        while (1) {
            unrankedCount = 0;
            for (unrankedSearchIndex = 0; unrankedSearchIndex < 4; unrankedSearchIndex++) {
                if (ranks[unrankedSearchIndex] == -1) {
                    unrankedCount++;
                    highestValue = values[unrankedSearchIndex];
                    break;
                }
            }

            if (unrankedCount == 0) {
                break;
            }
            for (j = 0; j < 4; j++) {
                if (values[j] > highestValue && ranks[j] == -1) {
                    highestValue = values[j];
                }
            }

            for (j = 0; j < 4; j++) {
                if (highestValue == values[j]) {
                    ranks[j] = nextRank;
                    rankedRowCount++;
                }
            }

            nextRank += rankedRowCount;
        }

        if (mIsRankSet == 0) {
            for (i = 0; i < 4; i++) {
                mRows[i].mRank = ranks[i];
            }
        }
    } else if (mIsTimeMode == 1) {
        s32 timeRanks[4];
        for (timeModeIndex = 0; timeModeIndex < 4; timeModeIndex++) {
            if ((gParticipantFlags[timeModeIndex] & 2) != 0) {
                timeValues[timeModeIndex] = mRows[timeModeIndex].mValue;
                timeRanks[timeModeIndex] = -1;
            } else {
                timeValues[timeModeIndex] = 0;
                timeRanks[timeModeIndex] = 4;
            }
        }

        nextRank = 0;
        rankedRowCount = 0;
        while (1) {
            unrankedCount = 0;
            for (j = 0; j < 4; j++) {
                if (timeRanks[j] == -1 && timeValues[j] > 0) {
                    lowestValue = timeValues[j];
                    unrankedCount++;
                    break;
                }
            }

            if (unrankedCount == 0) {
                break;
            }
            for (j = 0; j < 4; j++) {
                if (timeValues[j] < lowestValue && timeValues[j] > 0 && timeRanks[j] == -1) {
                    lowestValue = timeValues[j];
                }
            }

            tieCount = 0;
            for (j = 0; j < 4; j++) {
                if (lowestValue == timeValues[j]) {
                    timeRanks[j] = nextRank;
                    tieCount++;
                }
            }

            nextRank += tieCount;
        }

        for (j = 0; j < 4; j++) {
            if (timeRanks[j] == -1 && timeValues[j] == -1) {
                timeRanks[j] = nextRank;
            }
        }

        if (mIsRankSet == 0) {
            for (i = 0; i < 4; i++) {
                mRows[i].mRank = timeRanks[i];
            }
        }
    }
    hasDifferentRank = FALSE;
    for (rankCheckIndex = 1; rankCheckIndex < 4; rankCheckIndex++) {
        if ((gParticipantFlags[rankCheckIndex] & 2) != 0 && mRows[0].mRank != mRows[rankCheckIndex].mRank) {
            hasDifferentRank = TRUE;
            break;
        }
    }

    if (hasDifferentRank == 0) {
        mIsAllTied = 1;
    }
    placedRowCount = 0;
    presentParticipantCount = gPresentParticipantCount;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == mRows[j].mRank && (gParticipantFlags[j] & 2) != 0) {
                mRows[j].mPosY = placedRowCount * gRankRowLayoutYByCount[presentParticipantCount * 2 + 1] +
                                 gRankRowLayoutYByCount[presentParticipantCount * 2];
                placedRowCount++;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        mRows[i].mPosX = 128;
    }

    mHandlerFunc = &RankRows::AdvanceRevealFourth;
    mTimer = 48;
    mRevealedCount = 0;
}

void RankRows::AdvanceRevealFirst() {
    if (mTimer != 0) {
        mTimer--;
        return;
    }
    mTimer = 48;
    for (s32 i = 0; i < 4; i++) {
        if (mRows[i].mRank == 0 && (gParticipantFlags[i] & 2) != 0) {
            mRows[i].mIsShown = 1;
            mRevealedCount++;
            StartSound2(NCS_SE_MGS_TOUCH2);
        }
    }
    mHandlerFunc = &RankRows::AdvanceBlinkLocalRow;
}

void RankRows::AdvanceRevealSecond() {
    if (mTimer != 0) {
        mTimer--;
        return;
    }
    s32 shownRowCount = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mRows[i].mRank == 1 && (gParticipantFlags[i] & 2) != 0) {
            mRows[i].mIsShown = 1;
            mRevealedCount++;
            StartSound2(NCS_SE_MGS_TOUCH2);
            shownRowCount++;
        }
    }
    if (shownRowCount == 0) {
        mTimer = 0;
    } else {
        mTimer = 48;
    }
    mHandlerFunc = &RankRows::AdvanceRevealFirst;
}

void RankRows::AdvanceRevealThird() {
    if (mTimer != 0) {
        mTimer--;
        return;
    }
    mTimer = 48;
    s32 shownRowCount = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mRows[i].mRank == 2 && (gParticipantFlags[i] & 2) != 0) {
            mRows[i].mIsShown = 1;
            mRevealedCount++;
            StartSound2(NCS_SE_MGS_TOUCH2);
            shownRowCount++;
        }
    }
    if (shownRowCount == 0) {
        mTimer = 0;
    }
    mHandlerFunc = &RankRows::AdvanceRevealSecond;
}

void RankRows::AdvanceRevealFourth() {
    if (mTimer != 0) {
        mTimer--;
        return;
    }
    s32 shownRowCount = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mRows[i].mRank == 3 && (gParticipantFlags[i] & 2) != 0) {
            mRows[i].mIsShown = 1;
            mRevealedCount++;
            StartSound2(NCS_SE_MGS_TOUCH2);
            shownRowCount++;
        }
    }
    if (shownRowCount == 0) {
        mTimer = 0;
    } else {
        mTimer = 48;
    }
    mHandlerFunc = &RankRows::AdvanceRevealThird;
}

void RankRows::AdvanceBlinkLocalRow() {
    if (mTimer != 0) {
        mTimer--;
        return;
    }
    mBlinkFrames++;
    if (mBlinkFrames >= 24) {
        mBlinkFrames = 0;
        mRows[gOwnParticipantIndex].mIsShown ^= 1;
    }
    mIsRevealDone = 1;
}
