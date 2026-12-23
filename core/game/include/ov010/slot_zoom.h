#pragma once

#include "types.h"

class Vector;

class ReactiveObject;

struct DirectionFactors {
    /* 00 */ s32 mFactorX;
    /* 04 */ s32 mFactorY;
};

extern u8 gUseZoomClamp[];
extern u8 gUnreadSlotZoom[];
extern u8 gFollowLatch[];
extern s32 gZoomFrameCount[];
extern s32 gFollowX[];
extern u8 gZoomFactorCounts[][4];
extern s32 gZoomBeforeFactor[];
extern s32 gZoomPerCall[];
extern s32 gTargetZoom[];
extern s32 gZoomFactor[];
extern s32 gEdgeZoomRequestXs[];

struct OamSourceEntry;

class RoundBanner;

extern OamSourceEntry *gSlotValueBeforeDigitEntries[3];
extern OamSourceEntry *gDigitOamEntries[10];
extern OamSourceEntry gTimeUpTextEntries[4];

typedef void (RoundBanner::*RoundBannerFn)(void);

void StartZoomChange(s32 target, s32 frameCount, u8 slot, u8 useClamp);
void RequestEdgeZoom(s32 requestedX);
void ResetFollowXAndHoldTimer(void);
void ClearZoomFactorCounts(s32 slot);
void ResetSlotZoom(s32 zoom, s32 slot);
void SetSlotZoom(s32 zoom, s32 slot);

extern OamSourceEntry gLinkRoundBannerEntries[];
extern OamSourceEntry gDropInOamSourceEntries[];
extern s16 gZoomFactorLimits[];

void StartShowingAllWins(void);
void UpdateZoom(void);
void AdvanceZoomToTarget(void);
void AdvanceZoomToNormal(void);
void AdvanceEdgeZoom(void);

BOOL UpdateEdgeYOffset(s32 firstX, s32 secondX);

void ResetZoom(s32 zoom);

extern u16 gZoomHoldTimer;
extern s32 gZoomDecreasePerCall;
extern s32 gZoomIncreasePerCall;
extern s32 gZoomYOffset;
