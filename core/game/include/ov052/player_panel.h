#pragma once

#include "types.h"
#include "main/s16_point_xy.h"
#include "main/plane_vector.h"
#include "autoload_2/process_create_delete.h"

class S16PointXY;

struct ProcessKind;

extern ProcessKind gKindRecord304;

struct OamSourceEntry;

class ValueExchangeScreen;

class Process;

extern OamSourceEntry *gCoinIconsOamEntries[2];

class Process;

Process *CreateRoundScoreboard(void);

class PlayerPanel;

class PanelSlotInfo {
public:
    PanelSlotInfo();
    ~PanelSlotInfo();

    void SaveCoinCount();
    void RefreshCoinCount();
    void InitForSlot(u8 slotIndex);

    /* 00 */ u8 mCoinCount;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u8 mSlotIndex;
    /* 03 */ u8 mCharacter;
};

class WinMarks;

typedef BOOL (WinMarks::*WinMarksBoolPlayerPanelArgFn)(PlayerPanel *);

typedef void (WinMarks::*WinMarksVoidPlayerPanelArgFn)(PlayerPanel *);

struct WinMarksStateEntry {
    /* 00 */ WinMarksBoolPlayerPanelArgFn mEnterFunc;
    /* 08 */ WinMarksVoidPlayerPanelArgFn mStateFunc;
};

#define WIN_MARKS_STATE_SHOW_WINS 1

#define WIN_MARKS_STATE_SHRINK_NEW_MARK 2

#define WIN_MARKS_STATE_NEW_MARK_SHOWN 3

#define WIN_MARKS_STATE_NEW_MARK_HIDDEN 4

class LifeIcons;

typedef BOOL (LifeIcons::*LifeIconsEnterFn)();

typedef void (LifeIcons::*LifeIconsStateFn)(PlayerPanel *);

struct LifeIconsStateEntry {
    /* 00 */ LifeIconsEnterFn mEnterFunc;
    /* 08 */ LifeIconsStateFn mStateFunc;
};

#define LIFE_ICONS_STATE_UNTIL_PLAYER_DYING 0

#define LIFE_ICONS_STATE_BLINK_HIDDEN 1

#define LIFE_ICONS_STATE_BLINK_SHOWN 2

#define LIFE_ICONS_STATE_WHILE_PLAYER_DYING 3

#define LIFE_ICONS_STATE_LAST_LIFE_HIDDEN 4

#define LIFE_ICONS_STATE_LAST_LIFE_SHOWN 5

class CoinIcons;

typedef void (CoinIcons::*CoinIconsVoidPlayerPanelS32ArgFn)(PlayerPanel *, s32);

struct WinMarksLayout {
    /* 00 */ s32 mPlainImageIndex;
    /* 04 */ OamSourceEntry *mPlainImageRecord;
    /* 08 */ s32 mPaletteImageIndex;
    /* 0c */ OamSourceEntry *mPaletteImageRecord;
    /* 10 */ s32 mMarkImageIndices[3][3];
    /* 34 */ OamSourceEntry *mMarkRecord;
};

struct LifeIconsLayout {
    /* 00 */ OamSourceEntry *mIconOamEntry;
    /* 04 */ s32 mIconIndices[5];
};

struct CoinIconsLayout {
    /* 00 */ s32 mMarkerIndex;
    /* 04 */ s32 mIconIndices[10];
};

extern WinMarksLayout gWinMarksLayoutByCharacter[];
extern LifeIconsLayout gLifeIconLayoutByCharacter[];
extern const CoinIconsLayout gCoinIconsLayoutByCharacter[2];

BOOL IsPlayerDying(s32 slotIndex);

class WinMarks {
public:
    WinMarks();
    ~WinMarks();
    static WinMarksVoidPlayerPanelArgFn HandlerForGroup1(s32 use);
    static WinMarksBoolPlayerPanelArgFn HandlerForGroup2(s32 use);
    static WinMarksVoidPlayerPanelArgFn AdvanceNewMarkShownFunc();
    static WinMarksBoolPlayerPanelArgFn EnterShrinkNewMarkStateFunc();

    void HideMarks(PlayerPanel *panel);
    void StartShowingWins(PlayerPanel *panel);
    void DrawMarks(PlayerPanel *panel);
    void Update(PlayerPanel *panel);
    BOOL EnterHiddenState(PlayerPanel *panel);
    void AdvanceNewMarkHidden(PlayerPanel *panel);
    BOOL EnterNewMarkHiddenState(PlayerPanel *panel);
    void AdvanceNewMarkShown(PlayerPanel *panel);
    BOOL EnterNewMarkShownState(PlayerPanel *panel);
    void AdvanceShrinkNewMark(PlayerPanel *panel);
    BOOL EnterShrinkNewMarkState(PlayerPanel *panel);
    void AdvanceShowWins(PlayerPanel *panel);
    BOOL EnterShowWinsState(PlayerPanel *panel);
    void EnterStateByIndex(s32 stateIndex, PlayerPanel *panel);
    void Init(PlayerPanel *panel);

    /* 00 */ WinMarksVoidPlayerPanelArgFn mStateFunc;
    /* 08 */ PlaneVector mMarkScale;
    /* 14 */ s16 mTimer;
    /* 16 */ u8 mShownMarkBits;
    /* 17 */ u8 mIsVisible;
    /* 18 */ u8 mNewMarkIndex;
    /* 19 */ u8 mWinCount;
    /* 1a */ u8 mBlinkRemaining;
    /* 1b */ u8 pad_1b[0x1];
};

class LifeIcons {
public:
    LifeIcons();
    ~LifeIcons();
    static LifeIconsEnterFn HandlerForGroup1(s32 use);
    static LifeIconsStateFn HandlerForGroup3(s32 use);
    static LifeIconsEnterFn HandlerForGroup2(s32 use);
    static LifeIconsStateFn AdvanceWhilePlayerDyingFunc();
    static LifeIconsStateFn AdvanceBlinkShownFunc();

    void DrawIcons(PlayerPanel *panel);
    void Update(PlayerPanel *panel);
    void AdvanceLastLifeShown(PlayerPanel *panel);
    BOOL EnterLastLifeShownState();
    void AdvanceLastLifeHidden(PlayerPanel *panel);
    BOOL EnterLastLifeHiddenState();
    void AdvanceWhilePlayerDying(PlayerPanel *panel);
    BOOL EnterRemoveLifeState();
    void AdvanceBlinkShown(PlayerPanel *panel);
    BOOL EnterBlinkShownState();
    void AdvanceBlinkHidden(PlayerPanel *panel);
    BOOL EnterBlinkHiddenState();
    void AdvanceUntilPlayerDying(PlayerPanel *panel);
    void EnterStateByIndex(s32 stateIndex);
    void Init(PlayerPanel *panel);

    /* 00 */ LifeIconsStateFn mStateFunc;
    /* 08 */ s16 mTimer;
    /* 0a */ u8 mShownIconBits;
    /* 0b */ u8 mLivesRemaining;
    /* 0c */ u8 mBlinkRemaining;
    /* 0d */ u8 pad_0d[0x3];
};

typedef BOOL (CoinIcons::*CoinIconsBoolNoArgFn)();

struct CoinIconsStateEntry {
    /* 00 */ CoinIconsBoolNoArgFn mEnterFunc;
    /* 08 */ CoinIconsVoidPlayerPanelS32ArgFn mStateFunc;
};

#define COIN_ICONS_STATE_FOLLOW_COIN_COUNT 0

#define COIN_ICONS_STATE_BLINK_HIDDEN 1

#define COIN_ICONS_STATE_BLINK_SHOWN 2

#define COIN_ICONS_STATE_SLIDE_ICONS_TOGETHER 3

#define COIN_ICONS_STATE_SLIDE_ICONS_APART 4

class CoinIcons {
public:
    CoinIcons();
    ~CoinIcons();
    static CoinIconsVoidPlayerPanelS32ArgFn AdvanceFollowCoinCountFunc();
    static CoinIconsBoolNoArgFn EnterFollowCoinCountStateFunc();

    void DrawIcons(PlayerPanel *panel);
    void Update(PlayerPanel *panel, s32 winnerSlot);
    void AdvanceSlideIconsApart(PlayerPanel *panel, s32 winnerSlot);
    BOOL EnterSlideIconsApartState();
    void AdvanceSlideIconsTogether(PlayerPanel *panel, s32 winnerSlot);
    BOOL EnterSlideIconsTogetherState();
    void AdvanceBlinkShown(PlayerPanel *panel, s32 winnerSlot);
    BOOL EnterBlinkShownState();
    void AdvanceBlinkHidden(PlayerPanel *panel, s32 winnerSlot);
    BOOL EnterBlinkHiddenState();
    void AdvanceFollowCoinCount(PlayerPanel *panel, s32 winnerSlot);
    BOOL EnterFollowCoinCountState();
    void EnterStateByIndex(s32 stateIndex);
    void Init(PlayerPanel *panel);
    void StaggerPulseAngles();
    void ResetPulse();

    /* 00 */ CoinIconsVoidPlayerPanelS32ArgFn mStateFunc;
    /* 08 */ s32 mRowIndex;
    /* 0c */ S16PointXY mIconPositions[2][5];
    /* 34 */ PlaneVector mIconScales[6];
    /* 7c */ s16 mIconOffsetX[5];
    /* 86 */ s16 mIconOffsetPerCallX[5];
    /* 90 */ s16 mTimer;
    /* 92 */ u8 mShownIconBits;
    /* 93 */ u8 mLostIconCount;
    /* 94 */ u8 mFirstLostIconIndex;
    /* 95 */ u8 mBlinkRemaining;
    /* 96 */ u8 mShownCoinCount;
    /* 97 */ u8 pad_97[0x1];
    /* 98 */ u8 mUnk_98;
    /* 99 */ u8 mPulseBits;
    /* 9a */ u16 mPulseAngles[6];
    /* a6 */ u8 pad_a6[0x2];
};

class PlayerPanel : public PanelSlotInfo {
public:
    PlayerPanel();
    ~PlayerPanel();

    void HideWinMarks();
    void StartShowingWins();
    void Draw();
    void Update(s32 winnerSlot);
    void Init(u8 slotIndex);

    /* 04 */ CoinIcons mCoinIcons;
    /* ac */ LifeIcons mLifeIcons;
    /* bc */ WinMarks mWinMarks;
};

class RoundScoreboard : public EndOnFailedCreateProcess {
public:
    RoundScoreboard();
    virtual ~RoundScoreboard();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();

    void UpdateRoundWinner();
    BOOL IsNewDeathOnLastLife(s32 slotIndex);
    BOOL IsSecondAheadWithRandomTie(s32 firstCount, s32 secondCount);

    /* 5c */ PlayerPanel mPanels[2];
    /* 20c */ s32 mWinnerSlot;
    /* 210 */ u8 mWasDying[2];
    /* 212 */ u8 pad_212[0x2];
};

extern RoundScoreboard *gRoundScoreboard;
extern CoinIconsStateEntry gCoinIconsStateFuncs[];
extern WinMarksStateEntry gWinMarksStateFuncs[];
extern LifeIconsStateEntry gLifeIconsStateFuncs[];
