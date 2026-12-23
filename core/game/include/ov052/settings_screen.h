#pragma once

#include "types.h"

struct OamSourceEntry;
struct ProcessKind;

struct LoadedFile;

class Heap;

u8 GetGoalWinCount(void);

u8 GetEntryArchiveIndex(void);

u8 GetGoalCount(void);

void CreateArchiveHeap(void);

Heap *GetArchiveHeap(void);

void InitMainScreenVram(void);

extern OamSourceEntry *gDecidedRoundCountOamEntries[5];

extern OamSourceEntry *gEntryOamEntries[5];

extern OamSourceEntry *gFirstRowLevelOamEntries[3];

extern s32 gSecondRowLevelOamIndex[3];

extern OamSourceEntry *gSecondRowLevelOamEntries[3];

extern s32 gOwnTableAnchorIndices[2];

extern OamSourceEntry *gOwnTableOamEntries[2];

extern s32 gLivesLevelOamIndex[3];

extern OamSourceEntry *gLivesLevelOamEntries[3];

extern s32 gManualSelectionOamIndex[2];

extern OamSourceEntry *gManualSelectionOamEntries[2];

extern s32 gButtonAnchorIndices[8];

extern OamSourceEntry *gButtonOamEntries[2];

extern ProcessKind gKindRecord5;

class Process;

Process *CreateSettingsScreen(void);
