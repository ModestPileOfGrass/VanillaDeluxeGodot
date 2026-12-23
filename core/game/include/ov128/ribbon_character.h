#pragma once

#include "types.h"

void AddStackedPopup(s32 row, s32 number);

BOOL IsEveryArrayEntryAtStart(void);

void StartArrayLaunchUp(void);

void WriteLightsAndDrawArrayAndMarkers(void);

void AdvanceArray(void);

void ResetArrayAndSpeeds(u32 valueTens, s32 heightOffset);

void RefreshSpeedsFromSquared(s32 squared);

void RefreshHeightByRow(s32 heightOffset);

typedef struct HeightByRow {
    /* 00 */ s32 mFirstRowHeight;
    /* 04 */ s32 mSecondRowHeight;
} HeightByRow;

extern const HeightByRow gInitialHeightByRow;

extern const s32 gInitialLaunchSpeedY;

extern const s32 gInitialGravity;

extern const s32 gInitialVelocityYLimit;

extern const s32 gInitialMaxSpeedY;

extern const s32 gInitialLaunchSpeedX;
