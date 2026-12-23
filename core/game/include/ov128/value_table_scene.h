#pragma once

#include "types.h"

void DrawNumber(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase);

void DrawNumberWithMatrix(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 scale, u16 angle);

void DrawNumberUncapped(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase);

void DrawCenteredNumberAndEntry(s32 value);

void DrawFixedEntryOnScreen(s32 column, s32 row, s32 screen, s32 priority);

void SetTableFirstTwoIfLive(s32 firstValue, s32 secondValue);

s32 GetTableSecondIfLive(void);

s32 GetTableFirstOrDefaultIfLive(void);

void AddToTableIfLive(void);

void ClearTopValueBeatenIfLive(void);

void SetBestValueAndBeatTopIfLive(u32 value);

s32 GetBestValueIfLive(void);

void SetLatestValueAndBeatBestIfLive(u32 value);

s32 GetLatestValueIfLive(void);

u8 IsTopValueBeatenIfLive(void);

void SetTopValueIfLive(s32 value);

u32 GetTopValueIfLive(void);

s32 GetKindIfLive(void);

void StartStateAndClearRevealIfLive(s32 state);

void DrawEntryAndNumber(s32 value);

void DrawNumberAndEntry(s32 value, s32 digitCount);

void RemoveFromTargetAmountIfLive(s32 amount);

void AddToTargetAmountIfLive(s32 amount);
