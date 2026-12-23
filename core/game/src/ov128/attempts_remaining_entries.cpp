#include "main/sub_oam_entries.h"
#include "ov128/attempts_remaining_entries.h"

OamSourceEntry gAttemptsRemaining3Entries[4] = {
    {0x41f900ff, 0x16}, {0x41f900f0, 0x16}, {0x41f900e1, 0x16}, {0xd1f080e0, 0xffff001c}};
OamSourceEntry gAttemptsRemaining2Entries[3] = {{0x41f900f0, 0x16}, {0x41f900e1, 0x16}, {0xd1f080e0, 0xffff001c}};
OamSourceEntry gAttemptsRemaining1Entries[2] = {{0x41f900e1, 0x16}, {0xd1f080e0, 0xffff001c}};
OamSourceEntry *gAttemptsRemainingEntryTable[4] = {gAttemptsRemaining0Entries, gAttemptsRemaining1Entries,
                                                   gAttemptsRemaining2Entries, gAttemptsRemaining3Entries};
OamSourceEntry gFallerOamEntries[1] = {{0x81f000f8, 0xffff1010}};
OamSourceEntry gAttemptsRemaining0Entries[1] = {{0xd1f080e0, 0xffff001c}};
OamSourceEntry *gFallerOamEntry = gFallerOamEntries;
