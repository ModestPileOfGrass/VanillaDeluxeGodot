#include "ov129/entries_and_counters.h"
#include "ov129/multi_character.h"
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
#include "main/common.h"
#include "ov129/live_pool.h"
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

EntriesAndCounters *gLiveCounters;
const s32 gEntryLayoutXByCount[10] = {0, 0, 0x80, 0x80, 0x50, 0x60, 0x30, 0x50, 0x20, 0x40};
const s32 gSixDigitGlyphBases[4] = {0x1e, 0x5a, 0x32, 0x46};
const s32 gCounterGlyphBases[4] = {0x14, 0x50, 0, 0x28};

EntriesAndCounters::EntriesAndCounters() {
    gLiveCounters = this;
}

EntriesAndCounters::~EntriesAndCounters() {
    gLiveCounters = NULL;
}

void EntriesAndCounters::ResetAll() {
    ClearBlinkValuesAndOffset();
    ClearDisplayFlags();
    SetupEntriesAndCounters();
}

void EntriesAndCounters::ClearBlinkValuesAndOffset() {
    for (s32 i = 0; i < 4; i++) {
        mEntries[i].mIsBlinking = 0;
        mEntries[i].mIsBlinkOn = 0;
        mEntries[i].mBlinkFrames = 0;
        mCounters[i].mValue = 0;
    }
    mOffset.mX = 0;
    mOffset.mY = 0;
}

void EntriesAndCounters::AdvanceBlinkingAndOffsetMove() {
    AdvanceBlinking();
    AdvanceOffsetMove();
}

void EntriesAndCounters::DrawEntriesAndCounters() {
    if (mIsLocalEntryShown != 0) {
        DrawEntryByIndex(gOwnParticipantIndex, mLocalEntryPosX >> 12, mLocalEntryPosY >> 12, mLocalEntryDrawMode, -1);
    }
    for (s32 i = 0; i < 4; i++) {
        s8 drawMode;
        s32 counterColumn;
        if (mEntries[i].mIsShown != 0 && (mEntries[i].mIsBlinking == 0 || mEntries[i].mIsBlinkOn != 0)) {
            drawMode = mEntries[i].mDrawMode;
            DrawEntryByIndex(i, (mOffset.mX + mEntries[i].mPosX) >> 12, (mOffset.mY + mEntries[i].mPosY) >> 12,
                             drawMode, -1);
        }
        s32 shownValue;
        s32 value = mCounters[i].mValue;
        shownValue = value;
        if (value < 0 && mIsSigned != 0) {
            shownValue = -value;
        }
        s32 digitCount = 0;
        u32 remainingValue = shownValue;
        while (remainingValue != 0) {
            remainingValue /= 10;
            digitCount++;
        }
        if (mCounters[i].mIsShown != 0 && (mCounters[i].mIsBlinking == 0 || mCounters[i].mIsBlinkOn != 0)) {
            counterColumn = (mOffset.mX + mCounters[i].mPosX) >> 12;
            s32 counterLine = (mOffset.mY + mCounters[i].mPosY) >> 12;
            drawMode = mCounters[i].mDrawMode;
            s32 alignment = mCounters[i].mAlignment;
            s32 glyphBase = mCounters[i].mGlyphBase;
            if (digitCount == 0) {
                digitCount = 1;
            }
            if (mIsSigned != 0 && value < 0) {
                if (mUsesSixDigitDraw == 1) {
                    counterColumn -= digitCount * 4 + 2;
                    DrawEntryOnScreenWithNullMatrix(gMultiEntryLists[i + 14], counterColumn, counterLine, drawMode, -1);
                } else {
                    counterColumn -= digitCount * 8 + 2;
                    DrawEntryOnScreenWithNullMatrix(gMultiEntryLists[i + 14], counterColumn, counterLine, drawMode, -1);
                }
                counterColumn = ((mOffset.mX + mCounters[i].mPosX) >> 12) + 4;
            }
            if (mUsesSixDigitDraw == 1) {
                DrawSixDigitNumber(counterColumn, counterLine, shownValue, drawMode, -1, alignment, glyphBase);
            } else {
                DrawNumberByDivision(counterColumn, counterLine, shownValue, drawMode, -1, alignment, glyphBase);
            }
        }
        u8 localPlayer = gOwnParticipantIndex;
        if (mIsMarkerShown != 0 && localPlayer == i &&
            (mCounters[i].mIsBlinking == 0 || mCounters[i].mIsBlinkOn != 0)) {
            mMarkerFrames++;
            if (mMarkerFrames >= 50) {
                mMarkerFrames = 0;
                mMarkerFrameIndex ^= 1;
            }
            s32 markerIndex = mMarkerFrameIndex;
            s32 markerLeftColumn = (mMarkerLeftPosX + mOffset.mX) >> 12;
            s32 markerLine = (mOffset.mY + mCounters[i].mPosY) >> 12;
            if (mIsMarkerOnCounterLine == 0) {
                markerLine -= 16;
            }
            if (mUsesSixDigitDraw == 1) {
                DrawEntryOnScreenWithNullMatrix(gLocalMarkerEntries[markerIndex], markerLeftColumn - 16, markerLine,
                                                drawMode, -1);
                s32 markerRightColumn = (mMarkerRightPosX + mOffset.mX) >> 12;
                if (mIsMarkerOnCounterLine == 0) {
                    markerRightColumn += 8;
                } else if (mLocalAlignment == 0) {
                    markerRightColumn += digitCount * 4 + 2;
                } else if (mLocalAlignment == 1) {
                    markerRightColumn += 8;
                } else {
                    markerRightColumn += digitCount << 3;
                }
                DrawEntryOnScreenWithNullMatrix(gLocalMarkerEntries[markerIndex + 2], markerRightColumn, markerLine,
                                                drawMode, -1);
            } else {
                if (mIsMarkerOnCounterLine == 0) {
                    markerLeftColumn -= 14;
                } else {
                    markerLeftColumn -= 16;
                }
                DrawEntryOnScreenWithNullMatrix(gLocalMarkerEntries[markerIndex], markerLeftColumn, markerLine,
                                                drawMode, -1);
                s32 markerRightColumn = (mMarkerRightPosX + mOffset.mX) >> 12;
                if (mIsMarkerOnCounterLine == 0) {
                    markerRightColumn += 12;
                } else if (mLocalAlignment == 0) {
                    markerRightColumn += digitCount * 8 + 2;
                } else if (mLocalAlignment == 1) {
                    markerRightColumn += 12;
                } else {
                    markerRightColumn += digitCount << 4;
                }
                DrawEntryOnScreenWithNullMatrix(gLocalMarkerEntries[markerIndex + 2], markerRightColumn, markerLine,
                                                drawMode, -1);
            }
        }
    }
}

s32 EntriesAndCounters::ComputeCounterPosY(s32 playerIndex) {
    if (mHasOffsetMoveStarted != 0) {
        s32 screenGap = GetScreenGap();
        return mOffset.mY + mCounters[playerIndex].mPosY + 786432 + (screenGap << 12);
    } else {
        return mOffset.mY + mCounters[playerIndex].mPosY;
    }
}

void EntriesAndCounters::SetEntryPosXAndDrawMode(s32 position, s32 drawMode, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mEntries[i].mPosX = position;
            mEntries[i].mDrawMode = drawMode;
            if (i == gOwnParticipantIndex) {
                mMarkerLeftPosX = position;
            }
        }
    } else {
        mEntries[playerIndex].mPosX = position;
        mEntries[playerIndex].mDrawMode = drawMode;
        if (playerIndex == gOwnParticipantIndex) {
            mMarkerLeftPosX = position;
        }
    }
}

void EntriesAndCounters::SetCounterPosXAndDrawMode(s32 position, s32 drawMode, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mCounters[i].mPosX = position;
            mCounters[i].mDrawMode = drawMode;
            if (i == gOwnParticipantIndex) {
                mMarkerRightPosX = position;
            }
        }
    } else {
        mCounters[playerIndex].mPosX = position;
        mCounters[playerIndex].mDrawMode = drawMode;
        if (playerIndex == gOwnParticipantIndex) {
            mMarkerRightPosX = position;
        }
    }
}

void EntriesAndCounters::SetEntryPosYAndDrawMode(s32 position, s32 drawMode, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mEntries[i].mPosY = position;
            mEntries[i].mDrawMode = drawMode;
            if (i == gOwnParticipantIndex) {
                mMarkerLeftPosY = position;
            }
        }
    } else {
        mEntries[playerIndex].mPosY = position;
        mEntries[playerIndex].mDrawMode = drawMode;
        if (playerIndex == gOwnParticipantIndex) {
            mMarkerLeftPosY = position;
        }
    }
}

void EntriesAndCounters::SetCounterPosYAndDrawMode(s32 position, s32 drawMode, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mCounters[i].mPosY = position;
            mCounters[i].mDrawMode = drawMode;
            if (i == gOwnParticipantIndex) {
                mMarkerRightPosY = position;
            }
        }
    } else {
        mCounters[playerIndex].mPosY = position;
        mCounters[playerIndex].mDrawMode = drawMode;
        if (playerIndex == gOwnParticipantIndex) {
            mMarkerRightPosY = position;
        }
    }
}

void EntriesAndCounters::SetSixDigitDrawAndGlyphBases() {
    mUsesSixDigitDraw = 1;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mCounters[i].mGlyphBase = gSixDigitGlyphBases[i];
        }
    }
}

void AddToCounterIfLive(s32 playerIndex, s32 amount) {
    if (gLiveCounters == NULL) {
        return;
    }
    if ((gParticipantFlags[playerIndex] & 2) == 0) {
        return;
    }
    gLiveCounters->AddToCounter(playerIndex, amount);
}

void RemoveFromCounterIfLive(s32 playerIndex, s32 amount) {
    if (gLiveCounters == NULL) {
        return;
    }
    if ((gParticipantFlags[playerIndex] & 2) == 0) {
        return;
    }
    gLiveCounters->RemoveFromCounter(playerIndex, amount);
}

void HideCounterIfLive(s32 playerIndex) {
    if (gLiveCounters != NULL) {
        gLiveCounters->HideCounter(playerIndex);
    }
}

s16 GetCounterValueIfLive(s32 playerIndex) {
    if (gLiveCounters == NULL) {
        return 0;
    }
    return gLiveCounters->GetCounterValue(playerIndex);
}

u8 ComputeCounterRankIfLive(s32 playerIndex) {
    if (gLiveCounters == NULL) {
        return 3;
    }
    return gLiveCounters->ComputeCounterRank(playerIndex);
}

void EntriesAndCounters::StartEntryBlinking(s32 playerIndex) {
    mEntries[playerIndex].mIsBlinking = 1;
    mEntries[playerIndex].mIsBlinkOn = 1;
    mEntries[playerIndex].mBlinkFrames = 0;
}

void EntriesAndCounters::StopEntryBlinking(s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mEntries[i].mIsBlinking = 0;
            mEntries[i].mIsBlinkOn = 0;
        }
    } else {
        mEntries[playerIndex].mIsBlinking = 0;
        mEntries[playerIndex].mIsBlinkOn = 0;
    }
}

void StartBlinkingIfLive(s32 playerIndex, u8 blinkCycles) {
    if (gLiveCounters != NULL) {
        gLiveCounters->StartBlinking(playerIndex, blinkCycles);
    }
}

void EntriesAndCounters::SetCounterAlignment(u8 alignment, s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mCounters[i].mAlignment = alignment;
            if (i == gOwnParticipantIndex) {
                mLocalAlignment = alignment;
            }
        }
    } else {
        mCounters[playerIndex].mAlignment = alignment;
        if (playerIndex == gOwnParticipantIndex) {
            mLocalAlignment = alignment;
        }
    }
}

void EntriesAndCounters::SetCounterMaxKind(u8 maxKind) {
    for (s32 i = 0; i < 4; i++) {
        mCounters[i].mMaxKind = maxKind;
    }
}

void EntriesAndCounters::StartOffsetMove(s32 targetY) {
    mIsOffsetMoving = 1;
    mHasOffsetMoveStarted = mIsOffsetMoving;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && mEntries[i].mDrawMode == 1) {
            s32 screenGap = GetScreenGap();
            mEntries[i].mPosY = -(786432 - mEntries[i].mPosY + (screenGap << 12));
            mEntries[i].mDrawMode = 255;
            mCounters[i].mPosY = -(786432 - mCounters[i].mPosY + (screenGap << 12));
            mCounters[i].mDrawMode = 255;
        }
    }
    mOffsetSpeedPerCall = 4096;
    mOffsetTargetY = targetY + (GetScreenGap() << 12);
}

s16 EntriesAndCounters::GetCounterValue(s32 playerIndex) {
    return mCounters[playerIndex].mValue;
}

void EntriesAndCounters::PlaceEntriesAndCountersAtFixedY() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mEntries[i].mPosY = 671744;
            mCounters[i].mPosY = 737280;
        }
    }
}

void EntriesAndCounters::SetupEntriesAndCounters() {
    s32 participantIndex = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            s32 layoutIndex = gPresentParticipantCount * 2;
            mEntries[i].mPosX =
                participantIndex * gEntryLayoutXByCount[layoutIndex + 1] + gEntryLayoutXByCount[layoutIndex];
            participantIndex++;
            mEntries[i].mPosX = mEntries[i].mPosX << 12;
            mEntries[i].mPosY = 0x10000;
            mEntries[i].mDrawMode = 1;
            mEntries[i].mUnk_0e = 0;
            mEntries[i].mIsShown = 1;
            mCounters[i].mPosX = mEntries[i].mPosX;
            mCounters[i].mPosY = mEntries[i].mPosY + 0x10000;
            mCounters[i].mDrawMode = mEntries[i].mDrawMode;
            mCounters[i].mUnk_0e = mEntries[i].mUnk_0e;
            mCounters[i].mIsShown = 1;
            mCounters[i].mAlignment = 0;
            mCounters[i].mMaxKind = 0;
            mCounters[i].mGlyphBase = gCounterGlyphBases[i];
        }
    }
    mIsMarkerShown = 1;
    s32 localPlayer = gOwnParticipantIndex;
    mMarkerLeftPosX = mEntries[localPlayer].mPosX;
    mMarkerLeftPosY = mEntries[localPlayer].mPosY;
    mMarkerRightPosX = mCounters[localPlayer].mPosX;
    mMarkerRightPosY = mCounters[localPlayer].mPosY;
    mLocalAlignment = 0;
}

void EntriesAndCounters::ClearDisplayFlags() {
    for (s32 i = 0; i < 4; i++) {
        mEntries[i].mIsShown = 0;
        mCounters[i].mIsShown = 0;
    }
    mIsLocalEntryShown = 0;
    mIsOffsetMoving = 0;
    mHasOffsetMoveStarted = mIsOffsetMoving;
    mUsesSixDigitDraw = 0;
    mIsSigned = 0;
    mMarkerFrames = 0;
    mMarkerFrameIndex = 0;
    mIsMarkerOnCounterLine = 0;
    mIsMarkerShown = 0;
}

void EntriesAndCounters::AdvanceBlinking() {
    for (s32 i = 0; i < 4; i++) {
        if (mEntries[i].mIsBlinking != 0) {
            mEntries[i].mBlinkFrames++;
            if (mEntries[i].mBlinkFrames >= 16) {
                mEntries[i].mBlinkFrames = 0;
                mEntries[i].mIsBlinkOn ^= 1;
                if (mEntries[i].mIsBlinkOn == 0 && mEntries[i].mBlinkRemaining != 0) {
                    mEntries[i].mBlinkRemaining--;
                    if (mEntries[i].mBlinkRemaining == 0) {
                        mEntries[i].mBlinkRemaining = 0;
                        mEntries[i].mIsBlinking = 0;
                        mEntries[i].mIsBlinkOn = 0;
                    }
                }
            }
        }
        if (mCounters[i].mIsBlinking != 0) {
            mCounters[i].mBlinkFrames++;
            if (mCounters[i].mBlinkFrames >= 16) {
                mCounters[i].mBlinkFrames = 0;
                mCounters[i].mIsBlinkOn ^= 1;
                if (mCounters[i].mIsBlinkOn == 0 && mCounters[i].mBlinkRemaining != 0) {
                    mCounters[i].mBlinkRemaining--;
                    if (mCounters[i].mBlinkRemaining == 0) {
                        mCounters[i].mBlinkRemaining = 0;
                        mCounters[i].mIsBlinking = 0;
                        mCounters[i].mIsBlinkOn = 0;
                    }
                }
            }
        }
    }
}

void EntriesAndCounters::AdvanceOffsetMove() {
    if (mIsOffsetMoving == 0) {
        return;
    }
    mOffset.mY = mOffset.mY + mOffsetSpeedPerCall;
    mOffsetSpeedPerCall = mOffsetSpeedPerCall + 512;
    if (mOffset.mY >= mOffsetTargetY) {
        mOffset.mY = mOffsetTargetY;
        mIsOffsetMoving = 0;
    }
}

void EntriesAndCounters::AddToCounter(s32 playerIndex, s32 amount) {
    mCounters[playerIndex].mValue += amount;
    s32 maxValue = 9999;
    if (mCounters[playerIndex].mMaxKind == 1) {
        maxValue = 99999;
    } else if (mCounters[playerIndex].mMaxKind == 2) {
        maxValue = 99999;
    }
    if (mCounters[playerIndex].mValue >= maxValue) {
        mCounters[playerIndex].mValue = maxValue;
    }
}

void EntriesAndCounters::RemoveFromCounter(s32 playerIndex, s32 amount) {
    mCounters[playerIndex].mValue = mCounters[playerIndex].mValue - amount;
    if (mIsSigned == 0) {
        if (mCounters[playerIndex].mValue < 0) {
            mCounters[playerIndex].mValue = 0;
        }
    } else if (mCounters[playerIndex].mValue < -99) {
        mCounters[playerIndex].mValue = -99;
    }
}

void EntriesAndCounters::HideCounter(s32 playerIndex) {
    if (playerIndex == -1) {
        for (s32 i = 0; i < 4; i++) {
            mCounters[i].mIsShown = 0;
            if (i == gOwnParticipantIndex) {
                mIsMarkerShown = 0;
            }
        }
    } else {
        mCounters[playerIndex].mIsShown = 0;
        if (playerIndex == gOwnParticipantIndex) {
            mIsMarkerShown = 0;
        }
    }
}

void EntriesAndCounters::StartBlinking(s32 playerIndex, u8 blinkCycles) {
    mEntries[playerIndex].mIsBlinking = 1;
    mEntries[playerIndex].mIsBlinkOn = 1;
    mEntries[playerIndex].mBlinkRemaining = blinkCycles;
    mEntries[playerIndex].mBlinkFrames = 0;
    mCounters[playerIndex].mIsBlinking = 1;
    mCounters[playerIndex].mIsBlinkOn = 1;
    mCounters[playerIndex].mBlinkRemaining = blinkCycles;
    mCounters[playerIndex].mBlinkFrames = 0;
}

u8 EntriesAndCounters::ComputeCounterRank(s32 playerIndex) {
    s32 values[4];
    s32 ranks[4];
    if ((gParticipantFlags[playerIndex] & 2) == 0) {
        return 3;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            values[i] = mCounters[i].mValue;
            ranks[i] = -1;
        } else {
            ranks[i] = -2;
        }
    }
    s32 highestValue = 0;
    s32 nextRank = 0;
    while (1) {
        s32 hasUnrankedPlayer = 0;
        s32 i;
        for (i = 0; i < 4; i++) {
            if (ranks[i] == -1) {
                hasUnrankedPlayer++;
                highestValue = values[i];
                break;
            }
        }
        if (hasUnrankedPlayer == 0) {
            break;
        }
        for (i = 0; i < 4; i++) {
            if (values[i] > highestValue && ranks[i] == -1) {
                highestValue = values[i];
            }
        }
        s32 tiedCount = 0;
        for (i = 0; i < 4; i++) {
            if (highestValue == values[i] && ranks[i] != -2) {
                ranks[i] = nextRank;
                tiedCount++;
            }
        }
        nextRank += tiedCount;
    }
    return ranks[playerIndex];
}

BOOL EntriesAndCounters::IsCounterHighest(s32 playerIndex) {
    s16 ownValue = mCounters[playerIndex].mValue;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && i != playerIndex) {
            if (ownValue < mCounters[i].mValue) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOL EntriesAndCounters::DoCounterValuesMatch() {
    s16 firstValue = mCounters[0].mValue;
    for (s32 i = 1; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (firstValue != mCounters[i].mValue) {
                return FALSE;
            }
        }
    }
    return TRUE;
}
