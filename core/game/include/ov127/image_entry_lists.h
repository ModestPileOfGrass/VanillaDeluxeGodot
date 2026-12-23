#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct OamSourceEntry;
typedef struct ImageEntryLists {
    /* 00 */ OamSourceEntry *mFirstFrameEntries;
    /* 04 */ OamSourceEntry *mSecondFrameEntries;
    /* 08 */ OamSourceEntry *mThirdFrameEntries;
    /* 0c */ OamSourceEntry *mImageEntryLists[20];
    /* 5c */ OamSourceEntry *mOpponentFirstFrameEntries;
    /* 60 */ OamSourceEntry *mOpponentSecondFrameEntries;
    /* 64 */ OamSourceEntry *mOpponentThirdFrameEntries;
    /* 68 */ OamSourceEntry *mOpponentImageEntryLists[20];
} ImageEntryLists;

extern OamSourceEntry gImageOpponentThirdFrameEntries[];
extern OamSourceEntry gImageThirdFrameEntries[];
extern OamSourceEntry gImageSecondFrameEntries[];
extern OamSourceEntry gImageFirstFrameEntries[];
extern OamSourceEntry gImageOpponentFirstFrameEntries[];
extern OamSourceEntry gImageOpponentSecondFrameEntries[];
extern OamSourceEntry gImageEntryList43[];
extern OamSourceEntry gImageEntryList37[];
extern OamSourceEntry gImageEntryList26[];
extern OamSourceEntry gImageEntryList36[];
extern OamSourceEntry gImageEntryList35[];
extern OamSourceEntry gImageEntryList38[];
extern OamSourceEntry gImageEntryList44[];
extern OamSourceEntry gImageEntryList39[];
extern OamSourceEntry gImageEntryList29[];
extern OamSourceEntry gImageEntryList30[];
extern OamSourceEntry gImageEntryList40[];
extern OamSourceEntry gImageEntryList28[];
extern OamSourceEntry gImageEntryList27[];
extern OamSourceEntry gImageEntryList45[];
extern OamSourceEntry gImageEntryList31[];
extern OamSourceEntry gImageEntryList32[];
extern OamSourceEntry gImageEntryList41[];
extern OamSourceEntry gImageEntryList22[];
extern OamSourceEntry gImageEntryList21[];
extern OamSourceEntry gImageEntryList20[];
extern OamSourceEntry gImageEntryList19[];
extern OamSourceEntry gImageEntryList15[];
extern OamSourceEntry gImageEntryList16[];
extern OamSourceEntry gImageEntryList33[];
extern OamSourceEntry gImageEntryList17[];
extern OamSourceEntry gImageEntryList14[];
extern OamSourceEntry gImageEntryList13[];
extern OamSourceEntry gImageEntryList12[];
extern OamSourceEntry gImageEntryList11[];
extern OamSourceEntry gImageEntryList10[];
extern OamSourceEntry gImageEntryList9[];
extern OamSourceEntry gImageEntryList8[];
extern OamSourceEntry gImageEntryList7[];
extern OamSourceEntry gImageEntryList6[];
extern OamSourceEntry gImageEntryList5[];
extern OamSourceEntry gImageEntryList4[];
extern OamSourceEntry gImageEntryList3[];
extern OamSourceEntry gImageEntryList18[];
extern OamSourceEntry gImageEntryList34[];
extern OamSourceEntry gImageEntryList42[];
extern ImageEntryLists gImageEntryLists;
