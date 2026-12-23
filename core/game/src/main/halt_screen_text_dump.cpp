#include "main/halt_screen_text_dump.h"
#include "main/slot_input.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/halt_screen_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_3/thread_and_vram_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/course_table.h"
#include "autoload_2/vector.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/screen_transition.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "vram_load_2d_graphics.h"
#include "formatted_text_to_buffer.h"
#include "vram_load_3d_graphics.h"
#include "card_removal_handling.h"

const char gRegisterNames[] = "CPS"
                              "R00"
                              "R01"
                              "R02"
                              "R03"
                              "R04"
                              "R05"
                              "R06"
                              "R07"
                              "R08"
                              "R09"
                              "R10"
                              "R11"
                              "R12"
                              "SP "
                              "LR "
                              "PC4"
                              "SPs";

void WriteMapEntry(u16 *mapEntry, u16 entryBits, s8 character) {
    *mapEntry = entryBits + character;
}

void PrintStringToMap(u16 *mapEntry, u16 entryBits, const char *text) {
    s32 character;
    character = *text;
    while (character != 0) {
        WriteMapEntry(mapEntry, entryBits, *(text++));
        mapEntry++;
        character = *text;
    }
}

void PrintFormattedToMap(u16 *mapEntry, u16 entryBits, const char *format, char *argList) {
    char textBuffer[129];

    OS_VSNPrintf(textBuffer, 129, format, argList);
    PrintStringToMap(mapEntry, entryBits, textBuffer);
}

void PrintStringToMapWithBits(MapTextBits *mapTextBits, u16 *mapEntry, const char *text) {
    PrintStringToMap(mapEntry, mapTextBits->mEntryBits, text);
}

void PrintFormattedToMapWithBits(MapTextBits *mapTextBits, u16 *mapEntry, const char *format, ...) {
    char *argList;

    argList = (char *) (((u32) &format & ~3) + 4);
    PrintFormattedToMap(mapEntry, mapTextBits->mEntryBits, format, argList);
}

BOOL IsRangeInRamOrDtcm(u32 rangeStart, u32 rangeSize) {
    u32 rangeEnd;
    u32 dtcmBase;
    u32 dtcmEnd;
    u32 ramEnd;
    rangeEnd = rangeStart + rangeSize;
    dtcmBase = OS_GetDTCMAddress();
    dtcmEnd = dtcmBase + 0x4000;
    ramEnd = (OSi_MainExArenaEnabled != 0) ? ((s32) gWordBase) : (0x023ff000);
    if (rangeStart >= 0x2000000 && rangeEnd <= ramEnd || dtcmBase <= rangeStart && rangeEnd <= dtcmEnd) {
        return TRUE;
    }
    return FALSE;
}

// Prints the words of the range in hex, eight map entries apart, and stops at the first word outside RAM and DTCM.
void PrintMemoryWordsToMap(u16 *mapEntry, u32 rangeStart, u32 rangeSize) {
    u16 entryBits;
    u32 *wordPtr;
    u32 *endPtr;
    rangeSize &= ~3;
    entryBits = 0xd000;
    wordPtr = (u32 *) (rangeStart & ~3);
    endPtr = (u32 *) (rangeStart + rangeSize);
    MapTextBits mapTextBits;
    mapTextBits.mInitialEntryBits = entryBits;
    mapTextBits.mEntryBits = entryBits;
    if (wordPtr >= endPtr) {
        return;
    }
    do {
        if (IsRangeInRamOrDtcm((u32) wordPtr, 4) == 0) {
            return;
        }
        mapTextBits.mEntryBits = entryBits;
        PrintFormattedToMapWithBits(&mapTextBits, mapEntry, "%08x", *wordPtr);
        mapEntry += 8;
        entryBits ^= 0x3000;
        wordPtr += 1;
    } while (wordPtr < endPtr);
}

void PrintStackDumpToSubMap(void) {
    MapTextBits mapTextBits;
    u16 *haltScreenSubMap;
    u32 stackPointer;

    mapTextBits.mInitialEntryBits = 0xd000;
    mapTextBits.mEntryBits = HALT_SCREEN_MAP_ENTRY_BITS;
    haltScreenSubMap = gHaltScreenSubMap;
    if (gRegisterSnapshot != NULL) {
        stackPointer = gRegisterSnapshot[14];
    } else {
        stackPointer = gHaltScreenStackPointer;
    }
    PrintFormattedToMapWithBits(&mapTextBits, haltScreenSubMap + 0x20, "SP = %08X", stackPointer);
    if (IsRangeInRamOrDtcm(stackPointer, 4) == 0) {
        return;
    }
    PrintMemoryWordsToMap(haltScreenSubMap + 0x40, stackPointer, 0x160);
}

void PrintHaltScreenInfo(void) {
    u16 *const haltScreenMainMap = gHaltScreenMainMap;
    OSThread *thread;
    s32 statusValue;
    MapTextBits mapTextBits;
    s32 loopProcNumber;
    u16 profNameNumber;

    mapTextBits.mInitialEntryBits = 0xd000;
    mapTextBits.mEntryBits = HALT_SCREEN_MAP_ENTRY_BITS;
    PrintStringToMapWithBits(&mapTextBits, haltScreenMainMap, gBuildtimeText);
    if (CARD_IsPulledOut() != 0) {
        PrintStringToMapWithBits(&mapTextBits, haltScreenMainMap + 0x144, "GAME CARD is pulled out");
        return;
    }
    loopProcNumber = gLoopProcNumber;
    if (loopProcNumber != 0 && loopProcNumber < 6) {
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0xc0, "LoopProc %1u:%s", loopProcNumber,
                                    LookupLoopProcName(loopProcNumber));
    }
    profNameNumber = 0xffff;
    if (gCurrentObject != NULL) {
        if (gCurrentObject->mOwner != NULL) {
            profNameNumber = gCurrentObject->mOwner->mKindNumber;
        }
    } else {
        profNameNumber = gCreatingObjectId;
    }
    if (profNameNumber != 0xffff) {
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0xe0, "ProfName[%d]Step[%u]", profNameNumber,
                                    gCreatingObjectStep);
    }
    u32 *const registerSnapshot = gRegisterSnapshot;
    if (registerSnapshot != NULL) {
        for (u32 i = 0; i < 18; i++) {
            PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + (i + 2) * 32 + 20, "%.3s:%08X",
                                        gRegisterNames + i * 3, registerSnapshot[i]);
        }
        u32 *spsrCp15Words = &gRegisterSnapshot[25];
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x294, "SPSR%08X", spsrCp15Words[0]);
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x2b4, "CP15%08X", spsrCp15Words[1]);
    } else {
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x214, "SP  %08X", gHaltScreenStackPointer);
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x254, "PC4 %08X", gHaltScreenPcValue);
    }
    if (gHaltScreenString != 0) {
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x240, "%s:%u", gHaltScreenString,
                                    gHaltScreenNumber);
        PrintStringToMapWithBits(&mapTextBits, haltScreenMainMap + 0x260, gHaltScreenMessage);
    }
    statusValue = OS_GetProcMode();
    thread = OSi_ThreadInfo.mUnk_04;
    PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x40, "ID:%u mode:%02x", thread->mId, statusValue);
    PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x60, "S:%08x-%08x", thread->mStackTop,
                                thread->mStackBottom);
    statusValue = GetIrqStackErrorNumber();
    if (statusValue != 0) {
        PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x80, "IrqStkErr%u", statusValue);
        return;
    }
    s32 stackStatus = 0;
    thread = OSi_ThreadInfo.mUnk_08;
    while (thread != NULL) {
        stackStatus = OS_GetStackStatus(thread);
        if (stackStatus != 0) {
            break;
        }
        thread = thread->mNext;
    }
    if (thread == NULL) {
        return;
    }
    PrintFormattedToMapWithBits(&mapTextBits, haltScreenMainMap + 0x80, "StkErr%u:%u:%x", stackStatus, thread->mId,
                                thread->mStackWarningOffset);
}
