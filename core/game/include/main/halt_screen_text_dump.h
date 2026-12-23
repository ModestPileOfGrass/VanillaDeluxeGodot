#pragma once

#include "types.h"

struct OSThread;

typedef struct MapTextBits {
    /* 0x00 */ u16 mInitialEntryBits;
    /* 0x02 */ u16 mEntryBits;
} MapTextBits;
#define HALT_SCREEN_MAP_ENTRY_BITS 0xd000

extern s32 gLoopProcNumber;
extern u32 OSi_MainExArenaEnabled;
extern u8 gWordBase[];
extern const char gRegisterNames[];

#ifdef __cplusplus
extern "C" {
#endif
u32 OS_GetProcMode(void);
u32 OS_GetDTCMAddress(void);
#ifdef __cplusplus
}
#endif

void PrintHaltScreenInfo(void);
void PrintStackDumpToSubMap(void);
void PrintMemoryWordsToMap(u16 *mapEntry, u32 rangeStart, u32 rangeSize);
BOOL IsRangeInRamOrDtcm(u32 rangeStart, u32 rangeSize);
void PrintFormattedToMapWithBits(MapTextBits *mapTextBits, u16 *mapEntry, const char *format, ...);
void PrintStringToMapWithBits(MapTextBits *mapTextBits, u16 *mapEntry, const char *text);
void PrintFormattedToMap(u16 *mapEntry, u16 entryBits, const char *format, char *argList);
void PrintStringToMap(u16 *mapEntry, u16 entryBits, const char *text);
void WriteMapEntry(u16 *mapEntry, u16 entryBits, s8 character);
