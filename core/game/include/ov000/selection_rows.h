#pragma once

#include "types.h"

void StartScrollGrow(void);

class TileMapViewProcess;

class Process;

class SubScreen;

void DrawSelectionRows(void);
void UploadGameShowBgsStartShrink(void);
void AdvanceSelectionInput(void);
void InitSelectionRows(void);
void AdvanceScrollShrinkUntilZero(void);
void AdvanceRowOffsetsToZero(void);
void AdvanceScrollGrowHideBgsSetOffsets(void);
void AdvanceThirdRowOffsetGrow(void);
void AdvanceThirdRowOffsetShrink(void);
void AdvanceTimerThenZeroProgressOffsets(void);
void AdvanceRowOffsetsGrowThenWrite(void);

extern u8 gSelectedRow;
extern s32 gFirstRowOffsetX;
extern s32 gThirdRowOffset;
extern s32 gFirstRowValue;
extern s32 gSecondRowValue;
extern s32 gThirdRowExtraOffsetY;
extern s32 gSecondRowExtraOffsetX;

void DrawSelectionRows(void);

extern s8 gSelectionStateTimer;

void UploadShowBgsStartShrink(void);
void UploadGameShowBgsStartShrink(void);
void InitSelectionRows(void);
void AdvanceScrollShrinkUntilZero(void);
void AdvanceRowOffsetsGrowThenWrite(void);
void AdvanceTimerThenZeroProgressOffsets(void);
void AdvanceThirdRowOffsetShrink(void);
void AdvanceThirdRowOffsetGrow(void);
void AdvanceSelectionInput(void);
void AdvanceRowOffsetsToZero(void);
void AdvanceScrollGrowHideBgsSetOffsets(void);
void StartScrollGrow(void);

extern u8 gScrollProgress;
