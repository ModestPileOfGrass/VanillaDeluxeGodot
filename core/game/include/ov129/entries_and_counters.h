#pragma once

#include "types.h"
#include "main/plane_vector.h"

struct BlinkingEntry {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mBlinkFrames;
    /* 0a */ u8 pad_0a[0x2];
    /* 0c */ u8 mIsShown;
    /* 0d */ u8 mDrawMode;
    /* 0e */ u8 mUnk_0e;
    /* 0f */ u8 mIsBlinking;
    /* 10 */ u8 mIsBlinkOn;
    /* 11 */ u8 mBlinkRemaining;
    /* 12 */ u8 pad_12[0x2];
};

struct BlinkingCounter {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s16 mValue;
    /* 0a */ u16 mBlinkFrames;
    /* 0c */ u8 mIsShown;
    /* 0d */ u8 mDrawMode;
    /* 0e */ u8 mUnk_0e;
    /* 0f */ u8 mIsBlinking;
    /* 10 */ u8 mIsBlinkOn;
    /* 11 */ u8 mBlinkRemaining;
    /* 12 */ u8 mAlignment;
    /* 13 */ u8 mMaxKind;
    /* 14 */ u8 mGlyphBase;
    /* 15 */ u8 pad_15[0x3];
};

class EntriesAndCounters {
public:
    EntriesAndCounters();
    virtual ~EntriesAndCounters();
    BOOL DoCounterValuesMatch();
    BOOL IsCounterHighest(s32 playerIndex);
    u8 ComputeCounterRank(s32 playerIndex);
    void StartBlinking(s32 playerIndex, u8 blinkCycles);
    void HideCounter(s32 playerIndex);
    void RemoveFromCounter(s32 playerIndex, s32 amount);
    void AddToCounter(s32 playerIndex, s32 amount);
    void AdvanceOffsetMove();
    void AdvanceBlinking();
    void ClearDisplayFlags();
    void SetupEntriesAndCounters();
    void PlaceEntriesAndCountersAtFixedY();
    s16 GetCounterValue(s32 playerIndex);
    void StartOffsetMove(s32 targetY);
    void SetCounterMaxKind(u8 maxKind);
    void SetCounterAlignment(u8 alignment, s32 playerIndex);
    void StopEntryBlinking(s32 playerIndex);
    void StartEntryBlinking(s32 playerIndex);
    void SetSixDigitDrawAndGlyphBases();
    void SetCounterPosYAndDrawMode(s32 position, s32 drawMode, s32 playerIndex);
    void SetEntryPosYAndDrawMode(s32 position, s32 drawMode, s32 playerIndex);
    void SetCounterPosXAndDrawMode(s32 position, s32 drawMode, s32 playerIndex);
    void SetEntryPosXAndDrawMode(s32 position, s32 drawMode, s32 playerIndex);
    s32 ComputeCounterPosY(s32 playerIndex);
    void DrawEntriesAndCounters();
    void AdvanceBlinkingAndOffsetMove();
    void ClearBlinkValuesAndOffset();
    void ResetAll();

    /* 04 */ PlaneVector mOffset;
    /* 10 */ s32 mOffsetSpeedPerCall;
    /* 14 */ s32 mOffsetTargetY;
    /* 18 */ BlinkingEntry mEntries[4];
    /* 68 */ BlinkingCounter mCounters[4];
    /* c8 */ s32 mLocalEntryPosX;
    /* cc */ s32 mLocalEntryPosY;
    /* d0 */ u8 mIsLocalEntryShown;
    /* d1 */ s8 mLocalEntryDrawMode;
    /* d2 */ u8 pad_d2[0x2];
    /* d4 */ s32 mMarkerLeftPosX;
    /* d8 */ s32 mMarkerLeftPosY;
    /* dc */ s32 mMarkerRightPosX;
    /* e0 */ s32 mMarkerRightPosY;
    /* e4 */ s32 mLocalAlignment;
    /* e8 */ u16 mMarkerFrames;
    /* ea */ u8 pad_ea[0x2];
    /* ec */ u8 mIsMarkerShown;
    /* ed */ u8 mMarkerFrameIndex;
    /* ee */ u8 mIsMarkerOnCounterLine;
    /* ef */ u8 pad_ef[0x1];
    /* f0 */ s32 mUsesSixDigitDraw;
    /* f4 */ u8 pad_f4[0x4];
    /* f8 */ u8 mIsOffsetMoving;
    /* f9 */ u8 mHasOffsetMoveStarted;
    /* fa */ u8 mIsSigned;
    /* fb */ u8 pad_fb[0x1];
};

extern EntriesAndCounters *gLiveCounters;
extern const s32 gSixDigitGlyphBases[];
extern const s32 gCounterGlyphBases[];
extern const s32 gEntryLayoutXByCount[];

void StartBlinkingIfLive(s32 playerIndex, u8 blinkCycles);
u8 ComputeCounterRankIfLive(s32 playerIndex);
s16 GetCounterValueIfLive(s32 playerIndex);
void HideCounterIfLive(s32 playerIndex);
void RemoveFromCounterIfLive(s32 playerIndex, s32 amount);
void AddToCounterIfLive(s32 playerIndex, s32 amount);
