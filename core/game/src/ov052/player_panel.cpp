#include "ov052/player_panel.h"
#include "ov052/opponent_search_screen.h"
#include "types.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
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
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov000/sub_screen.h"
#include "ov052/settings_screen.h"
#include "ov052/file_table_slot8_oam_entries.h"
#include "ov052/common.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "ov000/course_scene.h"
#include "timing.h"

enum {
    HANDLER_ENTER_LAST_LIFE_SHOWN_STATE,
    HANDLER_ENTER_REMOVE_LIFE_STATE,
};

enum {
    HANDLER_ENTER_LAST_LIFE_HIDDEN_STATE,
    HANDLER_ENTER_LAST_LIFE_HIDDEN_STATE2,
};

enum {
    HANDLER_ADVANCE_NEW_MARK_HIDDEN,
    HANDLER_ADVANCE_SHOW_WINS,
};

enum {
    HANDLER_ADVANCE_LAST_LIFE_HIDDEN,
    HANDLER_ADVANCE_LAST_LIFE_SHOWN,
    HANDLER_ADVANCE_BLINK_HIDDEN,
    HANDLER_ADVANCE_UNTIL_PLAYER_DYING,
};

enum {
    HANDLER_ENTER_NEW_MARK_HIDDEN_STATE,
    HANDLER_ENTER_SHOW_WINS_STATE,
    HANDLER_ENTER_NEW_MARK_SHOWN_STATE,
    HANDLER_ENTER_HIDDEN_STATE,
};

static inline BOOL IsSlotPlayerKindDeath(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_DEATH;
}

inline CoinIconsVoidPlayerPanelS32ArgFn CoinIcons::AdvanceFollowCoinCountFunc() {
    return &CoinIcons::AdvanceFollowCoinCount;
}
inline LifeIconsEnterFn LifeIcons::HandlerForGroup1(s32 use) {
    return use == HANDLER_ENTER_LAST_LIFE_SHOWN_STATE ? &LifeIcons::EnterLastLifeShownState
                                                      : &LifeIcons::EnterRemoveLifeState;
}
WinMarksLayout gWinMarksLayoutByCharacter[2] = {{0x21,
                                                 gFileTableSlot8Tables0Entry21,
                                                 0x22,
                                                 gFileTableSlot8Tables0Entry13,
                                                 {{0x24, 0x24, 0x24}, {0x26, 0x27, 0x27}, {0x23, 0x24, 0x25}},
                                                 gFileTableSlot8Tables0Entry23},
                                                {0x28,
                                                 gFileTableSlot8Tables0Entry22,
                                                 0x29,
                                                 gFileTableSlot8Tables0Entry14,
                                                 {{0x2b, 0x2b, 0x2b}, {0x2d, 0x2e, 0x2e}, {0x2a, 0x2b, 0x2c}},
                                                 gFileTableSlot8Tables0Entry24}};
RoundScoreboard *gRoundScoreboard;
OamSourceEntry *gCoinIconsOamEntries[2] = {gFileTableSlot8Tables0Entry11, gFileTableSlot8Tables0Entry20};
CoinIconsStateEntry gCoinIconsStateFuncs[5] = {
    {CoinIcons::EnterFollowCoinCountStateFunc(), CoinIcons::AdvanceFollowCoinCountFunc()},
    {&CoinIcons::EnterBlinkHiddenState, &CoinIcons::AdvanceBlinkHidden},
    {&CoinIcons::EnterBlinkShownState, &CoinIcons::AdvanceBlinkShown},
    {&CoinIcons::EnterSlideIconsTogetherState, &CoinIcons::AdvanceSlideIconsTogether},
    {&CoinIcons::EnterSlideIconsApartState, &CoinIcons::AdvanceSlideIconsApart},
};
LifeIconsStateEntry gLifeIconsStateFuncs[6] = {
    {0, LifeIcons::HandlerForGroup3(HANDLER_ADVANCE_UNTIL_PLAYER_DYING)},
    {LifeIcons::HandlerForGroup2(HANDLER_ENTER_LAST_LIFE_HIDDEN_STATE2),
     LifeIcons::HandlerForGroup3(HANDLER_ADVANCE_BLINK_HIDDEN)},
    {&LifeIcons::EnterBlinkShownState, LifeIcons::AdvanceBlinkShownFunc()},
    {LifeIcons::HandlerForGroup1(HANDLER_ENTER_REMOVE_LIFE_STATE), LifeIcons::AdvanceWhilePlayerDyingFunc()},
    {LifeIcons::HandlerForGroup2(HANDLER_ENTER_LAST_LIFE_HIDDEN_STATE),
     LifeIcons::HandlerForGroup3(HANDLER_ADVANCE_LAST_LIFE_HIDDEN)},
    {LifeIcons::HandlerForGroup1(HANDLER_ENTER_LAST_LIFE_SHOWN_STATE),
     LifeIcons::HandlerForGroup3(HANDLER_ADVANCE_LAST_LIFE_SHOWN)},
};
WinMarksStateEntry gWinMarksStateFuncs[6] = {
    {0, 0},
    {WinMarks::HandlerForGroup2(HANDLER_ENTER_SHOW_WINS_STATE), WinMarks::HandlerForGroup1(HANDLER_ADVANCE_SHOW_WINS)},
    {WinMarks::EnterShrinkNewMarkStateFunc(), &WinMarks::AdvanceShrinkNewMark},
    {WinMarks::HandlerForGroup2(HANDLER_ENTER_NEW_MARK_SHOWN_STATE), WinMarks::AdvanceNewMarkShownFunc()},
    {WinMarks::HandlerForGroup2(HANDLER_ENTER_NEW_MARK_HIDDEN_STATE),
     WinMarks::HandlerForGroup1(HANDLER_ADVANCE_NEW_MARK_HIDDEN)},
    {WinMarks::HandlerForGroup2(HANDLER_ENTER_HIDDEN_STATE), 0},
};
inline WinMarksVoidPlayerPanelArgFn WinMarks::AdvanceNewMarkShownFunc() {
    return &WinMarks::AdvanceNewMarkShown;
}
inline LifeIconsEnterFn LifeIcons::HandlerForGroup2(s32 use) {
    return use == HANDLER_ENTER_LAST_LIFE_HIDDEN_STATE ? &LifeIcons::EnterLastLifeHiddenState
                                                       : &LifeIcons::EnterBlinkHiddenState;
}
inline WinMarksVoidPlayerPanelArgFn WinMarks::HandlerForGroup1(s32 use) {
    return use == HANDLER_ADVANCE_NEW_MARK_HIDDEN ? &WinMarks::AdvanceNewMarkHidden : &WinMarks::AdvanceShowWins;
}
inline CoinIconsBoolNoArgFn CoinIcons::EnterFollowCoinCountStateFunc() {
    return &CoinIcons::EnterFollowCoinCountState;
}
inline WinMarksBoolPlayerPanelArgFn WinMarks::EnterShrinkNewMarkStateFunc() {
    return &WinMarks::EnterShrinkNewMarkState;
}
inline LifeIconsStateFn LifeIcons::AdvanceWhilePlayerDyingFunc() {
    return &LifeIcons::AdvanceWhilePlayerDying;
}
LifeIconsLayout gLifeIconLayoutByCharacter[2] = {{gFileTableSlot8Tables0Entry15, {0x2f, 0x30, 0x31, 0x32, 0x33}},
                                                 {gFileTableSlot8Tables0Entry16, {0x34, 0x35, 0x36, 0x37, 0x38}}};
ProcessKind gKindRecord304 = {CreateRoundScoreboard, 0x130, 5};
inline LifeIconsStateFn LifeIcons::HandlerForGroup3(s32 use) {
    return use == HANDLER_ADVANCE_UNTIL_PLAYER_DYING ? &LifeIcons::AdvanceUntilPlayerDying
           : use == HANDLER_ADVANCE_BLINK_HIDDEN     ? &LifeIcons::AdvanceBlinkHidden
           : use == HANDLER_ADVANCE_LAST_LIFE_HIDDEN ? &LifeIcons::AdvanceLastLifeHidden
                                                     : &LifeIcons::AdvanceLastLifeShown;
}
inline WinMarksBoolPlayerPanelArgFn WinMarks::HandlerForGroup2(s32 use) {
    return use == HANDLER_ENTER_HIDDEN_STATE            ? &WinMarks::EnterHiddenState
           : use == HANDLER_ENTER_NEW_MARK_SHOWN_STATE  ? &WinMarks::EnterNewMarkShownState
           : use == HANDLER_ENTER_NEW_MARK_HIDDEN_STATE ? &WinMarks::EnterNewMarkHiddenState
                                                        : &WinMarks::EnterShowWinsState;
}
const CoinIconsLayout gCoinIconsLayoutByCharacter[2] = {  // PORT: C++ linkage, as in the header
    {0x10, {0xb, 0xc, 0xd, 0xe, 0xf, 0x11, 0x12, 0x13, 0x14, 0x15}},
    {0x1b, {0x16, 0x17, 0x18, 0x19, 0x1a, 0x1c, 0x1d, 0x1e, 0x1f, 0x20}},
};
inline LifeIconsStateFn LifeIcons::AdvanceBlinkShownFunc() {
    return &LifeIcons::AdvanceBlinkShown;
}
Process *CreateRoundScoreboard(void) {
    return new RoundScoreboard();
}

RoundScoreboard::RoundScoreboard() {}

RoundScoreboard::~RoundScoreboard() {}

s32 RoundScoreboard::TryInitOnCreate() {
    s32 i;
    gRoundScoreboard = this;
    for (i = 0; i < 2; i++) {
        mPanels[i].Init(i);
        mWasDying[i] = 0;
    }
    mWinnerSlot = -1;
    return TRUE;
}

BOOL RoundScoreboard::IsSecondAheadWithRandomTie(s32 firstCount, s32 secondCount) {
    BOOL isSecondAhead = FALSE;
    if (secondCount > firstCount) {
        isSecondAhead = TRUE;
    } else if (firstCount == secondCount) {
        isSecondAhead = (AdvanceRandomAndSetCaller() >> 12) & 1;
    }
    return isSecondAhead;
}

BOOL IsPlayerDying(s32 slotIndex) {
    SlotPlayer *slotPlayer = GetObjectBySlot(slotIndex);
    if (slotPlayer && IsSlotPlayerKindDeath(slotPlayer)) {
        return TRUE;
    }
    return FALSE;
}

BOOL RoundScoreboard::IsNewDeathOnLastLife(s32 slotIndex) {
    if (GetSlotLivesRemaining(slotIndex) <= 1 && mWasDying[slotIndex] == 0 && IsPlayerDying(slotIndex) != 0) {
        return TRUE;
    }
    return FALSE;
}

void RoundScoreboard::UpdateRoundWinner() {
    s32 firstCoinCount;
    s32 secondCoinCount;
    s32 goalCount;
    s32 winnerIndex;
    s32 slotIndex;
    SlotPlayer *slotPlayer;
    if (mWinnerSlot == -1) {
        firstCoinCount = GetCollectedCoinCount(0);
        secondCoinCount = GetCollectedCoinCount(1);
        goalCount = GetGoalCount();
        winnerIndex = -1;
        if (firstCoinCount >= goalCount) {
            if (secondCoinCount < goalCount) {
                winnerIndex = 0;
            } else {
                winnerIndex = IsSecondAheadWithRandomTie(firstCoinCount, secondCoinCount);
            }
        } else if (secondCoinCount >= goalCount) {
            winnerIndex = 1;
        }
        if (winnerIndex == -1 && gLivesLevel != 2) {
            if (IsNewDeathOnLastLife(0)) {
                if (IsNewDeathOnLastLife(1) == 0) {
                    winnerIndex = 1;
                } else {
                    winnerIndex = IsSecondAheadWithRandomTie(firstCoinCount, secondCoinCount);
                }
            } else if (IsNewDeathOnLastLife(1)) {
                winnerIndex = 0;
            }
        }
        if (winnerIndex != -1) {
            slotPlayer = GetObjectBySlot(winnerIndex);
            if (slotPlayer) {
                slotPlayer->FlagSelfAndOtherSlotObject();
                gWinsBySlot[winnerIndex]++;
                gLastWinnerSlot = winnerIndex;
                gDecidedRoundCount++;
                gIsKeyScrollDisabled[0] = 1;
                gIsKeyScrollDisabled[1] = 1;
                mWinnerSlot = winnerIndex;
            }
        }
        for (slotIndex = 0; slotIndex < 2; slotIndex++) {
            mWasDying[slotIndex] = IsPlayerDying(slotIndex);
        }
    } else {
        slotPlayer = GetObjectBySlot(mWinnerSlot);
        if (slotPlayer) {
            slotPlayer->FlagSelfAndOtherSlotObject();
        }
    }
}

s32 RoundScoreboard::AdvanceOnExecute() {
    s32 i;
    if (gMenuOpen != 0) {
        return TRUE;
    }
    for (i = 0; i < 2; i++) {
        mPanels[i].Update(mWinnerSlot);
    }
    UpdateRoundWinner();
    return TRUE;
}

s32 RoundScoreboard::DrawObject() {
    s32 i;
    for (i = 0; i < 2; i++) {
        mPanels[i].Draw();
    }
    return TRUE;
}

s32 RoundScoreboard::Release() {
    HideAllWinMarks();
    gRoundScoreboard = NULL;
    return TRUE;
}

PanelSlotInfo::PanelSlotInfo() {}

PanelSlotInfo::~PanelSlotInfo() {}

void PanelSlotInfo::InitForSlot(u8 slotIndex) {
    mCoinCount = 0;
    mUnk_01 = 0;
    mSlotIndex = slotIndex;
    mCharacter = GetSlotCharacter(mSlotIndex);
}

void PanelSlotInfo::RefreshCoinCount() {
    mCoinCount = GetCollectedCoinCount(mSlotIndex);
}

void PanelSlotInfo::SaveCoinCount() {
    mUnk_01 = mCoinCount;
}

CoinIcons::CoinIcons() {}

CoinIcons::~CoinIcons() {}

void CoinIcons::ResetPulse() {
    PlaneVector *scalePtr;
    PlaneVector *scaleEndPtr;
    for (scalePtr = &mIconScales[0], scaleEndPtr = scalePtr + 6; scalePtr != scaleEndPtr; scalePtr++) {
        scalePtr->mX = 0x1000;
        scalePtr->mY = 0x1000;
    }
    MI_CpuFill8(mPulseAngles, 0, sizeof(mPulseAngles));
    mPulseBits = 0;
}

void CoinIcons::StaggerPulseAngles() {
    u16 *anglePtr = &mPulseAngles[0];
    s32 i;
    s32 angleOffset;
    for (i = 0, angleOffset = 0; i < 6; i++) {
        *anglePtr++ = -angleOffset;
        angleOffset += 0x29f9;
    }
    mPulseBits = 0;
}

void CoinIcons::Init(PlayerPanel *panel) {
    const s32 *layoutIndexPtr = gCoinIconsLayoutByCharacter[panel->mCharacter].mIconIndices;
    S16PointXY *positionPtr = &mIconPositions[0][0];
    s32 i;
    s32 j;
    s32 k;
    CopyableS16Point position;
    mShownIconBits = 0;
    mRowIndex = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++) {
            GetFirstLayoutEntryPos(&position, *layoutIndexPtr);
            positionPtr->x = position.x;
            positionPtr->y = position.y;
            layoutIndexPtr++;
            positionPtr++;
        }
    }
    for (k = 0; k < 5; k++) {
        mIconOffsetX[k] = 0;
    }
    mLostIconCount = 0;
    mBlinkRemaining = 0;
    mLostIconCount = 0;
    mFirstLostIconIndex = 0;
    mTimer = 0;
    mShownCoinCount = 0;
    mUnk_98 = 0;
    ResetPulse();
    EnterStateByIndex(COIN_ICONS_STATE_FOLLOW_COIN_COUNT);
}

void CoinIcons::EnterStateByIndex(s32 stateIndex) {
    if (stateIndex < 5) {
        CoinIconsStateEntry *stateEntry = &gCoinIconsStateFuncs[stateIndex];
        if (stateEntry->mEnterFunc && !(this->*stateEntry->mEnterFunc)()) {
            return;
        }
        mStateFunc = stateEntry->mStateFunc;
    } else {
        mStateFunc = 0;
    }
}

BOOL CoinIcons::EnterFollowCoinCountState() {
    mTimer = 0;
    ResetPulse();
    if (mShownCoinCount == GetGoalCount() - 1) {
        StaggerPulseAngles();
    }
    return TRUE;
}

void CoinIcons::AdvanceFollowCoinCount(PlayerPanel *panel, s32 winnerSlot) {
    s32 strongPulseIcon;
    s32 coinCount = panel->mCoinCount;
    s32 i;
    BOOL isTenGoal;
    PlaneVector *scalePtr;
    PlaneVector *scaleEndPtr;
    u16 *anglePtr;
    if (winnerSlot == -1) {
        scalePtr = &mIconScales[0];
        scaleEndPtr = scalePtr + 6;
        anglePtr = &mPulseAngles[0];
        i = 0;
        if (GetGoalCount() == 10) {
            strongPulseIcon = 4;
        } else if (GetGoalCount() == 5) {
            strongPulseIcon = 3;
        } else {
            strongPulseIcon = 1;
        }
        if (mShownCoinCount == GetGoalCount() - 1 && scalePtr != scaleEndPtr) {
            do {
                if ((mPulseBits >> i) & 1) {
                    s32 sineValue = FX_SinIdx((u16) (s16) *anglePtr);
                    s32 pulseStrength;
                    if (*anglePtr < 0x8000) {
                        pulseStrength = i == strongPulseIcon ? 0xc00 : 0x4cd;
                    } else {
                        pulseStrength = 0x333;
                    }
                    s32 pulseScale = ((s32) (((s64) pulseStrength * sineValue + 0x800) >> 12)) + 0x1000;
                    scalePtr->mX = pulseScale;
                    scalePtr->mY = pulseScale;
                } else if (*anglePtr < 0x8000) {
                    mPulseBits |= 1 << i;
                }
                *anglePtr += 0x5ff;
                anglePtr++;
                scalePtr++;
                i++;
            } while (scalePtr != scaleEndPtr);
        }
    } else {
        ResetPulse();
    }
    if (coinCount == mShownCoinCount) {
        return;
    }
    isTenGoal = GetGoalCount() == 10;
    s32 coinDifference = coinCount - mShownCoinCount;
    if (coinDifference > 0) {
        if (isTenGoal && coinCount >= 5 && mShownCoinCount < 5) {
            mShownCoinCount = coinCount;
            EnterStateByIndex(COIN_ICONS_STATE_SLIDE_ICONS_TOGETHER);
            return;
        }
        s32 coinCountInRow;
        s32 bitIndex;
        if (isTenGoal && coinCount >= 5) {
            coinCountInRow = coinCount - 5;
        } else {
            coinCountInRow = coinCount;
        }
        mShownIconBits = 0;
        for (bitIndex = 0; bitIndex < coinCountInRow; bitIndex++) {
            mShownIconBits |= 1 << bitIndex;
        }
        mShownCoinCount = coinCount;
        EnterFollowCoinCountState();
        return;
    }
    if (isTenGoal && coinCount < 5 && mShownCoinCount >= 5) {
        mShownCoinCount = coinCount;
        EnterStateByIndex(COIN_ICONS_STATE_SLIDE_ICONS_TOGETHER);
        return;
    }
    mLostIconCount = -coinDifference;
    u8 firstLostIcon;
    if (isTenGoal && coinCount >= 5) {
        firstLostIcon = coinCount - 5;
    } else {
        firstLostIcon = coinCount;
    }
    mFirstLostIconIndex = firstLostIcon;
    mBlinkRemaining = 5;
    mShownCoinCount = coinCount;
    EnterStateByIndex(COIN_ICONS_STATE_BLINK_HIDDEN);
}

BOOL CoinIcons::EnterBlinkHiddenState() {
    s32 i;
    mTimer = 2;
    ResetPulse();
    for (i = 0; i < mLostIconCount; i++) {
        mShownIconBits &= ~(1 << (mFirstLostIconIndex + i));
    }
    return TRUE;
}

void CoinIcons::AdvanceBlinkHidden(PlayerPanel *panel, s32 winnerSlot) {
    if (mBlinkRemaining == 0) {
        EnterStateByIndex(COIN_ICONS_STATE_FOLLOW_COIN_COUNT);
        return;
    }
    if (mTimer == 0) {
        EnterStateByIndex(COIN_ICONS_STATE_BLINK_SHOWN);
    }
}

BOOL CoinIcons::EnterBlinkShownState() {
    s32 i;
    mTimer = 2;
    ResetPulse();
    mBlinkRemaining--;
    for (i = 0; i < mLostIconCount; i++) {
        mShownIconBits |= 1 << (mFirstLostIconIndex + i);
    }
    return TRUE;
}

void CoinIcons::AdvanceBlinkShown(PlayerPanel *panel, s32 winnerSlot) {
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(COIN_ICONS_STATE_BLINK_HIDDEN);
}

BOOL CoinIcons::EnterSlideIconsTogetherState() {
    s32 i;
    ResetPulse();
    if (mTimer == 0) {
        mTimer = 5;
    }
    for (i = 0; i < 5; i++) {
        mIconOffsetPerCallX[i] = (mIconPositions[0][0].x - mIconPositions[mRowIndex][i].x) / mTimer;
    }
    return TRUE;
}

void CoinIcons::AdvanceSlideIconsTogether(PlayerPanel *panel, s32 winnerSlot) {
    s32 i;
    if (mTimer == 0) {
        if (mShownCoinCount == 5) {
            for (i = 0; i < 5; i++) {
                mIconOffsetX[i] = 0;
            }
            mRowIndex = 1;
            mShownIconBits = 0;
            EnterStateByIndex(COIN_ICONS_STATE_FOLLOW_COIN_COUNT);
        } else {
            EnterStateByIndex(COIN_ICONS_STATE_SLIDE_ICONS_APART);
        }
    } else {
        for (i = 0; i < 5; i++) {
            mIconOffsetX[i] += mIconOffsetPerCallX[i];
        }
    }
}

BOOL CoinIcons::EnterSlideIconsApartState() {
    s32 bitIndex;
    s32 offsetIndex;
    s32 iconIndex;
    s32 rowCoinCount;
    ResetPulse();
    if (mTimer == 0) {
        mShownIconBits = 0;
        if (mShownCoinCount >= 5) {
            mRowIndex = 1;
            rowCoinCount = mShownCoinCount - 5;
        } else {
            mRowIndex = 0;
            rowCoinCount = mShownCoinCount;
        }
        for (bitIndex = 0; bitIndex < rowCoinCount; bitIndex++) {
            mShownIconBits |= 1 << bitIndex;
        }

        mTimer = 5;
        for (iconIndex = 0; iconIndex < 5; iconIndex++) {
            mIconOffsetX[iconIndex] = mIconPositions[0][0].x - mIconPositions[mRowIndex][iconIndex].x;
        }
    }
    for (offsetIndex = 0; offsetIndex < 5; offsetIndex++) {
        mIconOffsetPerCallX[offsetIndex] = -mIconOffsetX[offsetIndex] / mTimer;
    }

    return TRUE;
}

void CoinIcons::AdvanceSlideIconsApart(PlayerPanel *panel, s32 winnerSlot) {
    s32 i;
    if (mTimer == 0) {
        for (i = 0; i < 5; i++) {
            mIconOffsetX[i] = 0;
        }
        EnterStateByIndex(COIN_ICONS_STATE_FOLLOW_COIN_COUNT);
    } else {
        for (i = 0; i < 5; i++) {
            mIconOffsetX[i] += mIconOffsetPerCallX[i];
        }
    }
}

void CoinIcons::Update(PlayerPanel *panel, s32 winnerSlot) {
    if (mTimer > 0) {
        mTimer--;
    }
    if (mStateFunc) {
        (this->*mStateFunc)(panel, winnerSlot);
    }
}

void CoinIcons::DrawIcons(PlayerPanel *panel) {
    s32 goalCount = GetGoalCount();
    s32 scaleOffset = 0;
    s32 i;
    CopyableS16Point iconPosition;
    const CoinIconsLayout *layout = &gCoinIconsLayoutByCharacter[panel->mCharacter];
    if (mRowIndex == 1) {
        CopyableS16Point markerPosition;
        GetFirstLayoutEntryPos(&markerPosition, layout->mMarkerIndex);
        iconPosition = markerPosition;
        AddMainOamEntriesWithScale(gCoinIconsOamEntries[1], iconPosition.x, iconPosition.y, scaleOffset, 0, 0,
                                   &mIconScales[0], 0, NULL, 0);
        scaleOffset++;
    }
    for (i = 0; i < goalCount; i++) {
        if ((mShownIconBits >> i) & 1) {
            iconPosition = mIconPositions[mRowIndex][i];
            iconPosition.x += mIconOffsetX[i];
            AddMainOamEntriesWithScale(gCoinIconsOamEntries[0], iconPosition.x, iconPosition.y, 0, 0, 0,
                                       &mIconScales[scaleOffset + i], 0, NULL, 0);
        }
    }
}

LifeIcons::LifeIcons() {}

LifeIcons::~LifeIcons() {}

void LifeIcons::Init(PlayerPanel *panel) {
    s32 i;
    if (gLivesLevel == 2) {
        mLivesRemaining = 0;
        EnterStateByIndex(6);
    } else {
        mLivesRemaining = GetSlotLivesRemaining(panel->mSlotIndex);
        EnterStateByIndex(LIFE_ICONS_STATE_UNTIL_PLAYER_DYING);
    }
    mShownIconBits = 0;
    for (i = 0; i < mLivesRemaining; i++) {
        mShownIconBits |= 1 << i;
    }
    mTimer = 0;
    mBlinkRemaining = 0;
}

void LifeIcons::EnterStateByIndex(s32 stateIndex) {
    if (stateIndex < 6) {
        LifeIconsStateEntry *stateEntry = &gLifeIconsStateFuncs[stateIndex];
        if (stateEntry->mEnterFunc && !(this->*stateEntry->mEnterFunc)()) {
            return;
        }
        mStateFunc = stateEntry->mStateFunc;
    } else {
        mStateFunc = 0;
    }
}

void LifeIcons::AdvanceUntilPlayerDying(PlayerPanel *panel) {
    if (IsPlayerDying(panel->mSlotIndex) == 0) {
        return;
    }
    mBlinkRemaining = 3;
    EnterStateByIndex(LIFE_ICONS_STATE_BLINK_HIDDEN);
}

BOOL LifeIcons::EnterBlinkHiddenState() {
    mTimer = 10;
    mShownIconBits &= ~(1 << (mLivesRemaining - 1));
    return TRUE;
}

void LifeIcons::AdvanceBlinkHidden(PlayerPanel *panel) {
    if (mBlinkRemaining == 0) {
        EnterStateByIndex(LIFE_ICONS_STATE_WHILE_PLAYER_DYING);
        return;
    }
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(LIFE_ICONS_STATE_BLINK_SHOWN);
}

BOOL LifeIcons::EnterBlinkShownState() {
    mTimer = 10;
    mBlinkRemaining--;
    mShownIconBits |= 1 << (mLivesRemaining - 1);
    return TRUE;
}

void LifeIcons::AdvanceBlinkShown(PlayerPanel *panel) {
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(LIFE_ICONS_STATE_BLINK_HIDDEN);
}

BOOL LifeIcons::EnterRemoveLifeState() {
    if (mLivesRemaining != 0) {
        mLivesRemaining--;
    }
    return TRUE;
}

void LifeIcons::AdvanceWhilePlayerDying(PlayerPanel *panel) {
    if (IsPlayerDying(panel->mSlotIndex) != 0) {
        return;
    }
    if (mLivesRemaining == 1) {
        EnterStateByIndex(LIFE_ICONS_STATE_LAST_LIFE_HIDDEN);
    } else {
        EnterStateByIndex(LIFE_ICONS_STATE_UNTIL_PLAYER_DYING);
    }
}

BOOL LifeIcons::EnterLastLifeHiddenState() {
    mTimer = 10;
    mShownIconBits &= ~(1 << (mLivesRemaining - 1));
    return TRUE;
}

void LifeIcons::AdvanceLastLifeHidden(PlayerPanel *panel) {
    if (IsPlayerDying(panel->mSlotIndex) != 0) {
        mBlinkRemaining = 3;
        EnterStateByIndex(LIFE_ICONS_STATE_BLINK_HIDDEN);
        return;
    }
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(LIFE_ICONS_STATE_LAST_LIFE_SHOWN);
}

BOOL LifeIcons::EnterLastLifeShownState() {
    mTimer = 10;
    mShownIconBits |= 1 << (mLivesRemaining - 1);
    return TRUE;
}

void LifeIcons::AdvanceLastLifeShown(PlayerPanel *panel) {
    if (IsPlayerDying(panel->mSlotIndex) != 0) {
        mBlinkRemaining = 3;
        EnterStateByIndex(LIFE_ICONS_STATE_BLINK_HIDDEN);
        return;
    }
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(LIFE_ICONS_STATE_LAST_LIFE_HIDDEN);
}

void LifeIcons::Update(PlayerPanel *panel) {
    if (mTimer > 0) {
        mTimer--;
    }
    if (mStateFunc) {
        (this->*mStateFunc)(panel);
    }
}

void LifeIcons::DrawIcons(PlayerPanel *panel) {
    LifeIconsLayout *layout = &gLifeIconLayoutByCharacter[panel->mCharacter];
    s32 *positionIndexPtr = layout->mIconIndices;
    s32 i;
    for (i = 0; i < mLivesRemaining; i++, positionIndexPtr++) {
        if ((mShownIconBits >> i) & 1) {
            volatile CopyableS16Point drawPosition;
            CopyableS16Point decodedPosition;
            GetFirstLayoutEntryPos(&decodedPosition, *positionIndexPtr);
            drawPosition.x = decodedPosition.x;
            drawPosition.y = decodedPosition.y;
            AddMainOamEntriesWithScale(layout->mIconOamEntry, drawPosition.x, drawPosition.y, 0, 0, 0, NULL, 0, NULL,
                                       0);
        }
    }
}

WinMarks::WinMarks() {}

WinMarks::~WinMarks() {}

void WinMarks::Init(PlayerPanel *panel) {
    mShownMarkBits = 0;
    mIsVisible = 0;
    mNewMarkIndex = 0xff;
    mTimer = 0;
    mWinCount = gWinsBySlot[panel->mSlotIndex];
    mMarkScale.mX = 0x1000;
    mMarkScale.mY = 0x1000;
    EnterStateByIndex(0, panel);
}

void WinMarks::EnterStateByIndex(s32 stateIndex, PlayerPanel *panel) {
    if (stateIndex < 6) {
        WinMarksStateEntry *stateEntry = &gWinMarksStateFuncs[stateIndex];
        if (stateEntry->mEnterFunc && !(this->*stateEntry->mEnterFunc)(panel)) {
            return;
        }
        mStateFunc = stateEntry->mStateFunc;
    } else {
        mStateFunc = 0;
    }
}

BOOL WinMarks::EnterShowWinsState(PlayerPanel *panel) {
    s32 i;
    mTimer = 20;
    for (i = 0; i < mWinCount; i++) {
        mShownMarkBits |= 1 << i;
    }
    return TRUE;
}

void WinMarks::AdvanceShowWins(PlayerPanel *panel) {
    mIsVisible = 1;
    if (mTimer != 0) {
        return;
    }
    u8 winCount = gWinsBySlot[panel->mSlotIndex];
    if (winCount != mWinCount) {
        mNewMarkIndex = winCount - 1;
        EnterStateByIndex(WIN_MARKS_STATE_SHRINK_NEW_MARK, panel);
    } else {
        EnterStateByIndex(0, panel);
    }
}

BOOL WinMarks::EnterShrinkNewMarkState(PlayerPanel *panel) {
    mMarkScale.mX = 0x2000;
    mMarkScale.mY = 0x2000;
    mShownMarkBits |= 1 << mNewMarkIndex;
    mTimer = 20;
    return TRUE;
}

void WinMarks::AdvanceShrinkNewMark(PlayerPanel *panel) {
    if (mTimer == 0) {
        mMarkScale.mX = 0x1000;
        mMarkScale.mY = 0x1000;
        mBlinkRemaining = 5;
        EnterStateByIndex(WIN_MARKS_STATE_NEW_MARK_SHOWN, panel);
    } else {
        mMarkScale.mX -= 0xcd;
        mMarkScale.mY = mMarkScale.mX;
    }
}

BOOL WinMarks::EnterNewMarkShownState(PlayerPanel *panel) {
    mTimer = 8;
    mShownMarkBits |= 1 << mNewMarkIndex;
    return TRUE;
}

void WinMarks::AdvanceNewMarkShown(PlayerPanel *panel) {
    if (mBlinkRemaining == 0) {
        EnterStateByIndex(0, panel);
        return;
    }
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(WIN_MARKS_STATE_NEW_MARK_HIDDEN, panel);
}

BOOL WinMarks::EnterNewMarkHiddenState(PlayerPanel *panel) {
    mTimer = 5;
    mBlinkRemaining--;
    mShownMarkBits &= ~(1 << mNewMarkIndex);
    return TRUE;
}

void WinMarks::AdvanceNewMarkHidden(PlayerPanel *panel) {
    if (mTimer != 0) {
        return;
    }
    EnterStateByIndex(WIN_MARKS_STATE_NEW_MARK_SHOWN, panel);
}

BOOL WinMarks::EnterHiddenState(PlayerPanel *panel) {
    mShownMarkBits = 0;
    mIsVisible = 0;
    return TRUE;
}

void WinMarks::Update(PlayerPanel *panel) {
    if (mTimer > 0) {
        mTimer--;
    }
    if (mStateFunc) {
        (this->*mStateFunc)(panel);
    }
}

void WinMarks::DrawMarks(PlayerPanel *panel) {
    WinMarksLayout *layout;
    s32 *markImageIndexPtr;
    u8 paletteIndex;
    s32 i;
    if (mIsVisible == 0) {
        return;
    }
    layout = &gWinMarksLayoutByCharacter[panel->mCharacter];
    markImageIndexPtr = layout->mMarkImageIndices[GetGoalWinCount() - 1];
    paletteIndex = 0;
    for (i = 0; i < 3; i++, markImageIndexPtr++) {
        if (mShownMarkBits >> i & 1) {
            volatile PlaneVector markScale(0x1000, 0x1000);
            if (mNewMarkIndex == i) {
                markScale.mX = mMarkScale.mX;
                markScale.mY = mMarkScale.mY;
            }
            AddMainOamEntriesAtEntryPos(*markImageIndexPtr, layout->mMarkRecord, 0, 0, 0, (PlaneVector *) &markScale, 0,
                                        NULL, 0, 0, 0);
        }
    }

    if (panel->mSlotIndex == gCurrentSlot) {
        paletteIndex = 6;
    }
    AddMainOamEntriesAtEntryPos(layout->mPaletteImageIndex, layout->mPaletteImageRecord, 0, paletteIndex, 0, 0, 0, NULL,
                                0, 0, 0);
    AddMainOamEntriesAtEntryPos(layout->mPlainImageIndex, layout->mPlainImageRecord, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
}

void WinMarks::StartShowingWins(PlayerPanel *panel) {
    EnterStateByIndex(WIN_MARKS_STATE_SHOW_WINS, panel);
}

void WinMarks::HideMarks(PlayerPanel *panel) {
    EnterStateByIndex(5, panel);
}

PlayerPanel::PlayerPanel() {}

PlayerPanel::~PlayerPanel() {}

void PlayerPanel::Init(u8 slotIndex) {
    InitForSlot(slotIndex);
    mCoinIcons.Init(this);
    mLifeIcons.Init(this);
    mWinMarks.Init(this);
}

void PlayerPanel::Update(s32 winnerSlot) {
    RefreshCoinCount();
    mCoinIcons.Update(this, winnerSlot);
    mLifeIcons.Update(this);
    mWinMarks.Update(this);
    SaveCoinCount();
}

void PlayerPanel::Draw() {
    mCoinIcons.DrawIcons(this);
    mLifeIcons.DrawIcons(this);
    mWinMarks.DrawMarks(this);
}

void PlayerPanel::StartShowingWins() {
    mWinMarks.StartShowingWins(this);
}

void PlayerPanel::HideWinMarks() {
    mWinMarks.HideMarks(this);
}
