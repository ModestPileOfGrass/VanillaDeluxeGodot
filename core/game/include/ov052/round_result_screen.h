#pragma once

#include "types.h"

struct ProcessKind;

extern ProcessKind gKindRecord10;

struct OamSourceEntry;

extern s32 gOwnWinsOamIndexIfLastWinner[3];

extern OamSourceEntry *gOwnWinsOamEntriesKindZero[3];

extern OamSourceEntry *gOtherWinsOamEntriesKindZero[3];

extern s32 gOtherWinsOamIndexIfLastWinner[2];

extern OamSourceEntry *gOwnWinsOamEntriesKindOne[3];

extern OamSourceEntry *gOtherWinsOamEntriesKindOne[3];

extern s32 gOtherWinsOamIndexIfNotLastWinner[3];

extern s32 gOwnWinsOamIndexIfNotLastWinner[2];

extern OamSourceEntry gFirstButtonOamEntries[12];

extern OamSourceEntry gSecondButtonOamEntries[12];

class Process;

Process *CreateRoundResultScreen(void);
