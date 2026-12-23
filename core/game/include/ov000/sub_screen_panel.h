#pragma once

#include "types.h"

struct OamSourceEntry;

class SubScreenPanel;

typedef void (SubScreenPanel::*SubScreenPanelIndexFn)(s32);

extern OamSourceEntry *gLivesDigitEntriesByCharacter[];

extern OamSourceEntry *gProgressMarkerEntriesByCharacter[];

extern const u16 gPickedCreateKinds[6];

extern const u32 gPickedCreateParams[6];

extern const s32 gPickLimitsEqualCoins[6];

extern const s32 gPickLimitsMoreCoinsGoalCount3[12];

extern const s32 gPickLimitsFewerCoinsGoalCount3[12];

extern const s32 gPickLimitsMoreCoinsGoalCount5[18];

extern const s32 gPickLimitsMoreCoinsGoalCount10[18];

extern const s32 gPickLimitsFewerCoinsGoalCount5[18];

extern const s32 gPickLimitsFewerCoinsGoalCount10[18];

extern const u32 gCollectiblePulseScales[20];

extern s32 gLastNonNegativeSlotProgress[2];

u8 GetGoalCount(void);

extern "C" {
void CreatePickedProcessByCoinsAndSound(s32 slotIndex);
}

void SetSlotPowerAndStartBoxState(s32 slot, u32 storedPower);

struct MarkerPulse {
    /* 00 */ PlaneVector mScale;
    /* 0c */ u16 mAngle;
    /* 0e */ u8 mPrevMarkerPresent;
    /* 0f */ u8 mPulsesRemaining;
};

// Values of SubScreenPanel.mButtonState[slot]; CURRENT_FADE_OUT acts only on the current slot.
#define SUB_SCREEN_PANEL_BUTTON_WAIT_MOVE 1

#define SUB_SCREEN_PANEL_BUTTON_MOVE_IN 2

#define SUB_SCREEN_PANEL_BUTTON_WAIT_INPUT 3

#define SUB_SCREEN_PANEL_BUTTON_GROW 4

#define SUB_SCREEN_PANEL_BUTTON_SHRINK 5

#define SUB_SCREEN_PANEL_BUTTON_FADE_OUT 6

#define SUB_SCREEN_PANEL_BUTTON_CURRENT_FADE_OUT 7

#define SUB_SCREEN_PANEL_REMEMBERED_UNTIL_FLAG 0

#define SUB_SCREEN_PANEL_REMEMBERED_ADVANCING_Y 1

#define SUB_SCREEN_PANEL_REMEMBERED_FIXED_Y 2

class SubScreenPanel;
typedef void (SubScreenPanel::*SubScreenPanelIndexFn)(s32);
typedef void (SubScreenPanel::*SubScreenPanelVoidNoArgFn)();
class SubScreenPanel {
public:
    SubScreenPanel();
    virtual ~SubScreenPanel();
    s32 AdvanceRememberedMarkerOffsetY();
    void AdvanceMarkerPulse();
    void ResetMarkerPulse();
    void CycleSubBg1ScreenAndPalette();
    u32 IsBoxActive(s32 slot);
    void LoadSubBg3Screen();
    void ShrinkMosaic();
    void ReloadBg3ScreenAtFullMosaic();
    void GrowMosaic();
    void AdvanceMosaicTransition();
    void DrawButton(s32 slot);
    void DrawProgressMarker(s32 originX, s32 originY);
    void DrawPlayerProgressMarker(s32 slot, s32 originX, s32 originY);
    void DrawProgressBar(s32 originX, s32 originY);
    void DrawBoxAndProgressBar(s32 slot);
    void DrawBoxAndContent(s32 slot);
    void DrawCollectiblesAndStartPulses();
    void DrawScoreDigits();
    void DrawLivesDigits();
    void DrawAndAdvanceProgressMarkers();
    void DrawWorldAndNodeKindEntries();
    void DrawPanel(s32 slot);
    void RefreshDigitsAndCollectibleScales(s32 slot);
    void EnterBoxShrinkToNormalState(s32 slot);
    void CreateObjectAndResetBox(s32 slot);
    void EnterBoxFallState(s32 slot);
    void EnterBoxResetScaleState(s32 slot);
    void EnterBoxGrowToNormalState(s32 slot);
    void ResetBoxState(s32 slot);
    void StartHintAndEnterNextBoxState(s32 slot);
    void EnterNextBoxState(s32 slot);
    void ShrinkBoxScaleToNormal(s32 slot);
    void GrowBoxScaleFromZero(s32 slot);
    void AdvanceBoxFall(s32 slot);
    void ResetBoxScale(s32 slot);
    void GrowBoxScaleToNormal(s32 slot);
    void ShrinkBoxScaleFromNormal(s32 slot);
    void RefreshBoxScaleFromTable(s32 slot);
    void AdvanceBoxState(s32 slot);
    u8 ComputeDigitCount(u32 value);
    u32 ComputePackedDigits(u32 remainingValue);
    void DrawBoxAndProgressBarWrapper(s32 slot);
    void DrawBoxProgressAndButtonForFadeOut(s32 slot);
    void DrawBoxProgressAndButtonForShrink(s32 slot);
    void DrawBoxProgressAndButtonForGrow(s32 slot);
    void DrawBoxProgressAndButtonForStart(s32 slot);
    void DrawBoxProgressAndButton(s32 slot);
    void DrawBoxProgressAndScrollSubBgs(s32 slot);
    void DrawPanelOrBoxAndProgressBar(s32 slot);
    void DrawByButtonState(s32 slot);
    void AdvanceCurrentSlotFadeOutAfterTimer(s32 slot);
    void AdvanceFadeOutAfterTimer(s32 slot);
    void ShrinkButtonScale(s32 slot);
    void GrowButtonScale(s32 slot);
    void StartIfTouchedOrPressed(s32 slot);
    void MoveButtonIn(s32 slot);
    void MoveButtonAfterTimer(s32 slot);
    void RefreshSlotPanel(s32 slot);
    void AdvanceButtonState(s32 slot);
    void LoadSubScreenGraphics(s32 slot);
    static SubScreenPanelVoidNoArgFn HandlerForGroup1(s32 use);
    static SubScreenPanelIndexFn HandlerForGroup2(s32 use);
    static SubScreenPanelIndexFn HandlerForGroup3(s32 use);
    /* 04 */ s32 mRememberedMarkerPrevOffsetYFixed;
// One per call of the function that steps the remembered marker offset; zero when the marker motion
// starts and at each step of the coefficient index.
    /* 08 */ s32 mRememberedMarkerFrames;
    /* 0c */ s32 mRememberedMarkerOffsetY;
    /* 10 */ s32 mCreateX[2];
    /* 18 */ s32 mCreateY[2];
    /* 20 */ s32 mHintTimer[3];
    /* 2c */ u8 pad_2c[4];
    /* 30 */ s32 mFallRate[2];
    /* 38 */ u16 mCreateKind[2];
    /* 3c */ s32 mCreateParam[2];
    /* 44 */ s32 mLivesDigits[2];
    /* 4c */ u8 pad_4c[0x5c - 0x4c];
    /* 5c */ s32 mScoreDigits[2];
    /* 64 */ u8 mLivesDigitCount[2];
    /* 66 */ u8 pad_66[4];
    /* 6a */ u8 mScoreDigitCount[2];
    /* 6c */ u8 mMosaicState;
    /* 6d */ u8 mMosaicTimer;
    /* 6e */ u8 mMosaicLevel;
    /* 6f */ u8 mTileFrameIndex;
    /* 70 */ u8 mTileFrameTimer;
    /* 71 */ u8 mPaletteIndex;
    /* 72 */ u8 mPaletteTimer;
    /* 73 */ u8 mRememberedMarkerState;
    /* 74 */ u8 mRememberedMarkerCoefficientIndex;
    /* 75 */ u8 pad_75[0x78 - 0x75];
    /* 78 */ PlaneVector mPanelOffset[2];
    /* 90 */ PlaneVector mButtonOffset[2];
    /* a8 */ s16 mButtonTimer[2];
    /* ac */ u8 mButtonState[2];
    /* ae */ u8 mInitialWins[2];
    /* b0 */ u8 mIsContentShown[2];
    /* b2 */ u8 mButtonAddend[2];
    /* b4 */ MarkerPulse mMarkerPulse;
    /* c4 */ PlaneVector mCollectibleScales[3];
    /* e8 */ s32 mCollectiblePulseIndex[3];
    /* f4 */ u8 mCollectiblePulseCount[3];
};

extern s32 gCurrentSlot;

extern u8 gSubBg3ScreenIndex;

extern u8 gStarCoinPulseFlags;

extern u32 gIsCheckpointFlagDefeated;

extern u16 gBoxAngles[];

extern u32 gBoxYOffsets[];

extern u32 gBoxStates[];

extern u32 gBoxStateTimers[];

extern const u16 gStoredPowerCreateKinds[6];
extern const u32 gStoredPowerCreateParams[5];
