#pragma once

#include "types.h"

struct MtxFx43;

struct Quaternion;

class Vector;

void WriteQuaternionBetweenVectors(Quaternion *quat, Vector *firstVector, Vector *secondVector);
void WriteRotationMatrixAtOrigin(Quaternion *quat, MtxFx43 *matrix);

struct MtxFx43;

struct Quaternion;

void WriteRotationMatrix(Quaternion *quat, MtxFx43 *matrix);

struct Quaternion;

extern s32 gRoundCount;
extern s32 gRoundIndex;
extern s32 gStoredEntryIndex;
extern s32 gChoiceIndex;
extern s32 gPressedEntry;
extern s32 gMenuLevel;

u8 IsChoiceOwnIndex(void);

s32 GetChoiceIndex(void);

void SetChoiceIndex(u8 choiceIndex);

s32 GetPressedEntry(void);

void SetMenuLevel(u32 menuLevel);

s32 GetCursorIndex(void);

void SetCursorIndex(s32 cursorIndex);

s32 GetRoundIndex(void);
s32 GetRoundCount(void);

void SetRoundCount(s32 roundCount);

s32 GetStoredEntryIndex(void);

void SetStoredEntryIndex(s32 storedEntryIndex);
void SetRoundIndex(s32 roundIndex);
void SetPressedEntry(s32 pressedEntry);

s32 GetMenuLevel(void);

extern const Quaternion gIdentityQuaternion;
extern s32 gCursorIndex;
