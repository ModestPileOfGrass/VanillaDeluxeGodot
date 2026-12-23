#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct OamSourceEntry;
typedef struct ConfirmButtonEntries {
    /* 00 */ OamSourceEntry *mNotAllDiceHomeEntries;
    /* 04 */ OamSourceEntry *mAllDiceHomeEntries;
} ConfirmButtonEntries;

extern ConfirmButtonEntries gConfirmButtonEntries;
extern OamSourceEntry gConfirmButtonNotAllDiceHomeEntries[];
extern OamSourceEntry gConfirmButtonAllDiceHomeEntries[];
