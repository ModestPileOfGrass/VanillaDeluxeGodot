#pragma once

#include "types.h"

class Camera;
struct OamMatrixRecord;

// DrawNumberByDivision alignment: the digit cells are centered on drawX.
#define NUMBER_ALIGNMENT_CENTERED_ON_X 0

// DrawNumberByDivision alignment: the last digit is drawn at drawX and the others to its left.
#define NUMBER_ALIGNMENT_LAST_DIGIT_AT_X 1

// DrawNumberByDivision alignment: the first digit is drawn at drawX and the others to its right.
#define NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X 2

void DrawSixDigitNumber(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase);

void DrawFourDigitNumberWithMatrix(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 scale, u16 angle,
                                   s32 glyphBase);

void DrawNumberByDivision(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase);
void DrawNumberPlusOneAndEntry(s32 valueMinusOne, s32 drawX, s32 drawY, s32 drawMode, s32 drawArg);
void DrawEntryByIndex(s32 entryIndex, s32 drawX, s32 drawY, s32 drawMode, s32 drawArg);
void DrawCenteredTimerAndEntry(s32 value);
void DrawMultiEntryList2(s32 drawX, s32 drawY, s32 drawMode, s32 drawArg);
void StartLiveSceneState(s32 state);

s32 GetPlayerInOrder(s32 slot);
s32 ComputeSoundPanFromCenterX(s32 centerOffset);

void StartSoundWithPitchAndPanFromX(s32 soundId, s32 centerOffset, s32 pitch);
void StartSoundWithIdOffsetAndPanFromX(s32 offsetIndex, s32 soundId, s32 centerOffset);
void StartSoundWithPanFromX(s32 soundId, s32 centerOffset);

class LiveScene;

extern LiveScene *gLiveScene;
extern Camera *gCurrentCamera;
extern Camera *gFirstCamera;
extern Camera *gSecondCamera;
extern s32 gPlayerOrder[4];
extern OamMatrixRecord gSubOamCopy[128];
