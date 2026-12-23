#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_kinds.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "main/input_repeat.h"
#include "autoload_3/end_fade_hook.h"
#include "main/connection_callback_queue.h"
#include "overlay_ids.h"
#include "ov055/file_buffer_array.h"
#include "autoload_2/vector.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/byte_exchange.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"

const u8 gOverlayIdRowOrder[16] = {15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};

const RowFifteenOverlayEntry gRowFifteenOverlayEntries[10] = {
    {0, -1, 0},
    {1, 55, SetFileBufferToOverlayArray},
    {1, -1, 0},
    {1, 55, SetFileBufferToOverlayArray},
    {1, 55, SetFileBufferToOverlayArray},
    {1, -1, 0},
    {1, -1, 0},
    {1, -1, 0},
    {0, -1, 0},
    {1, 55, SetFileBufferToOverlayArray},
};

const s32 gOverlayIdTable[16][10] = {
    {22, 23, 24, 25, 26, 27, 28, 29, 30, 31},           {32, 33, 34, 35, 36, 37, 38, 39, 40, 41},
    {56, 57, 58, 59, 60, 61, 62, 63, 64, 65},           {66, 67, 68, 69, 70, 71, 72, 73, 74, 75},
    {42, 43, 44, 45, 46, 47, 48, 49, 50, 51},           {76, 77, 78, 79, 80, 81, 82, 83, 84, 85},
    {86, 87, 88, 89, 90, 91, 92, 93, 94, 95},           {96, 97, 98, 99, 100, 101, 102, 103, 104, 105},
    {106, 107, 108, 109, 110, 111, 112, 113, 114, 115}, {116, 117, 118, 119, 120, 121, 122, 123, 124, 125},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1},           {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1},           {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1},           {12, 13, 14, 15, 16, 17, 18, 19, 20, 21},
};

u8 gEndFadeRequestBlocked = TRUE;  // PORT: C++ linkage, as in the header
u8 gEndFadeLatch = TRUE;  // PORT: C++ linkage, as in the header

static inline BOOL IsWirelessStageOrStatusBitSet(void) {
    return (gCurrentStage != 0 && IsWirelessState8To10() != 0) || (gStatusBits & 0x2000) != 0;
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

u32 AdvanceRandomAndSetCaller(void) {
    // PORT: was `mov callerAddress, lr`. Only recorded, never used by game logic.
    u32 callerAddress = (u32) __builtin_return_address(0);

    gRandomCallerAddress = callerAddress;
    gRandomAdvanceCount++;
    return AdvanceRandomState(&gByteExchangeRandomState.mStateWord);  // PORT: the original leaves the result in r0
}

s32 AdvanceRandomAndSetCallerShifted(void) {
    // PORT: was `mov callerAddress, lr`. Only recorded, never used by game logic.
    u32 callerAddress = (u32) __builtin_return_address(0);

    gRandomCallerAddress = callerAddress;
    gRandomAdvanceCount++;
    return (AdvanceRandomState(&gByteExchangeRandomState.mStateWord) & 0x7fffffff) >> 19;
}

BOOL SetStatusBitsIfZero(s32 loadArcGroupResult) {
    if (loadArcGroupResult != 0) {
        return TRUE;
    }
    gStatusBits |= 0x2000;
    return ConnectionMB_IsMultiBootChild() != 0;
}

void ClearEndFadeRequestAndNotifyHook(void) {
    EndHook *endHook = gEndHook;

    gIsEndFadeRequested = FALSE;
    if (endHook != NULL) {
        endHook->NotifyEndFadeRequestCleared();
    }
}

void UpdateEndFadeRequest(void) {
    if (gIsEndFadeRequested != 0) {
        return;
    }
    if (gEndFadeLatch != 0) {
        if (gIsEndFadeBitsHeld == 0) {
            gEndFadeLatch = FALSE;
        }
        return;
    }
    if (gEndFadeRequestBlocked != 0) {
        return;
    }
    if (gIsEndFadeBitsHeld == 0) {
        return;
    }
    if (ConnectionMB_IsMultiBootChild() != 0) {
        gStatusBits |= 0x8000;
    } else {
        gIsEndFadeRequested = TRUE;
        gEndFadeLatch = TRUE;
    }
}

EndHook::EndHook() {}

EndHook::~EndHook() {}

void EndHook::NotifyEndFadeRequestCleared() {}

void NopBeforeSetWrapPositionFunc(void) {}

void NopAfterInitGlobalDefaults(void) {}

s32 GetOverlayIdForHighKind(s32 kindNumber) {
    if (IsKindNumberInOv128Range(kindNumber) != 0) {
        return (s32) SDK_OVERLAY_OV128_ID;
    }
    if (IsKindNumberWithoutOverlay(kindNumber) != 0) {
        return -1;
    }
    switch (kindNumber) {
        case 0x153:
            return (s32) SDK_OVERLAY_OV126_ID;

        case 0x14a:

        case 0x14b:

        case 0x14e:

        case 0x14f:

        case 0x150:

        case 0x151:

        case 0x152:
            return (s32) SDK_OVERLAY_OV129_ID;

        case 0x146:
            return (s32) SDK_OVERLAY_OV001_ID;
    }

    return -1;
}

s32 GetOverlayIdForLowKind(s32 kindNumber) {
    s32 overlayId = -1;
    switch (kindNumber) {
        case 0:
            overlayId = (s32) SDK_OVERLAY_OV001_ID;
            break;

        case 4:
            overlayId = (s32) SDK_OVERLAY_OV009_ID;
            break;

        case 14:
            overlayId = (s32) SDK_OVERLAY_OV004_ID;
            break;

        case PROCESS_KIND_SAVE_RESET_SCENE:
            overlayId = (s32) SDK_OVERLAY_OV005_ID;
            break;

        case 16:
            overlayId = (s32) SDK_OVERLAY_OV006_ID;
            break;

        case 17:
            overlayId = (s32) SDK_OVERLAY_OV007_ID;
            break;

        case 7:

        case 8:

        case 9:

        case 12:
            overlayId = (s32) SDK_OVERLAY_OV008_ID;
            break;

        case PROCESS_KIND_ENTRY_MENU_PROCESS:
            overlayId = (s32) SDK_OVERLAY_OV002_ID;
            break;

        case 3:

        case 13:
            overlayId = (s32) SDK_OVERLAY_OV010_ID;
            break;

        case 6:
            overlayId = (s32) SDK_OVERLAY_OV052_ID;
            break;
    }
    return overlayId;
}

BOOL TryLoadOverlayUnlessNone(s32 overlayId) {
    if (overlayId == -1) {
        return FALSE;
    }
    return TryLoadOverlayAndCountReference(overlayId);
}

void DecrementOverlayCountUnlessNone(s32 overlayId) {
    if (overlayId == -1) {
        return;
    }
    DecrementOverlayCountOrHalt(overlayId);
}

s32 LoadOverlaysForLowKind(s32 kindNumber) {
    s32 overlayId = GetOverlayIdForLowKind(kindNumber);
    if (overlayId != -1) {
        if (overlayId == (s32) SDK_OVERLAY_OV010_ID || overlayId == (s32) SDK_OVERLAY_OV009_ID ||
            overlayId == (s32) SDK_OVERLAY_OV005_ID || overlayId == (s32) SDK_OVERLAY_OV008_ID) {
            TryLoadOverlayUnlessNone((s32) SDK_OVERLAY_OV011_ID);
            if (IsLinkSessionActive()) {
                TryLoadOverlayUnlessNone((s32) SDK_OVERLAY_OV052_ID);
            } else {
                TryLoadOverlayUnlessNone((s32) SDK_OVERLAY_OV054_ID);
            }
        }
        TryLoadOverlayUnlessNone(overlayId);
        if (IsWirelessStageOrStatusBitSet()) {
            return 3;
        }
    }
    return 2;
}

void ReleaseOverlaysForLowKind(s32 kindNumber) {
    s32 overlayId = GetOverlayIdForLowKind(kindNumber);
    if (overlayId == -1) {
        return;
    }
    DecrementOverlayCountUnlessNone(overlayId);
    if (overlayId == (s32) SDK_OVERLAY_OV010_ID || overlayId == (s32) SDK_OVERLAY_OV009_ID ||
        overlayId == (s32) SDK_OVERLAY_OV005_ID || overlayId == (s32) SDK_OVERLAY_OV008_ID) {
        if (IsLinkSessionActive()) {
            DecrementOverlayCountUnlessNone((s32) SDK_OVERLAY_OV052_ID);
        } else {
            DecrementOverlayCountUnlessNone((s32) SDK_OVERLAY_OV054_ID);
        }
        DecrementOverlayCountUnlessNone((s32) SDK_OVERLAY_OV011_ID);
    }
}

s32 LoadOverlaysForHighKind(s32 kindNumber) {
    s32 overlayId = GetOverlayIdForHighKind(kindNumber);
    if (overlayId != -1) {
        if (overlayId == (s32) SDK_OVERLAY_OV128_ID || overlayId == (s32) SDK_OVERLAY_OV129_ID) {
            TryLoadOverlayUnlessNone((s32) SDK_OVERLAY_OV127_ID);
        }
        TryLoadOverlayUnlessNone(overlayId);
        if (IsWirelessStageOrStatusBitSet()) {
            return 3;
        }
    }
    return 2;
}

void ReleaseOverlaysForHighKind(s32 kindNumber) {
    s32 overlayId = GetOverlayIdForHighKind(kindNumber);
    if (overlayId == -1) {
        return;
    }
    DecrementOverlayCountUnlessNone(overlayId);
    if (overlayId == (s32) SDK_OVERLAY_OV128_ID || overlayId == (s32) SDK_OVERLAY_OV129_ID) {
        DecrementOverlayCountUnlessNone((s32) SDK_OVERLAY_OV127_ID);
    }
}

void SetupKindOverlayHooks(void) {
    if (GetMainFunctionIndex() == 0) {
        gLoadKindOverlaysHook = LoadOverlaysForLowKind;
        gReleaseKindOverlaysHook = ReleaseOverlaysForLowKind;
    } else {
        gLoadKindOverlaysHook = LoadOverlaysForHighKind;
        gReleaseKindOverlaysHook = ReleaseOverlaysForHighKind;
    }
}

void LoadOrReleaseOverlaysByRowValues(u8 *rowSelections, s32 shouldLoad) {
    BOOL hasFlaggedEntry;
    s32 flaggedColumn;
    s32 row;
    s32 column;
    s32 i;
    const u8 *rowOrderCursor;

    gCourseSetupFlags &= ~0x40;
    hasFlaggedEntry = FALSE;
    gSlotBufferNext = NULL;
    gSlotBufferRemaining = 0;
    if (rowSelections == NULL) {
        return;
    }
    rowOrderCursor = gOverlayIdRowOrder;
    for (i = 0; i < 16; i++) {
        row = *rowOrderCursor;
        column = rowSelections[row] - 1;
        if (column >= 0 && column < 10) {
            if (gOverlayIdTable[row][column] != -1) {
                if (shouldLoad != 0) {
                    TryLoadOverlayUnlessNone(gOverlayIdTable[row][column]);
                } else {
                    DecrementOverlayCountUnlessNone(gOverlayIdTable[row][column]);
                }
            }
            if (row == 15) {
                if (gRowFifteenOverlayEntries[column].mSetsCourseSetupFlag != 0) {
                    hasFlaggedEntry = TRUE;
                    gCourseSetupFlags |= 0x40;
                    flaggedColumn = column;
                }
            }
        }
        rowOrderCursor++;
    }
    if (hasFlaggedEntry == 0) {
        return;
    }
    if (gRowFifteenOverlayEntries[flaggedColumn].mOverlayId == -1) {
        return;
    }
    if (shouldLoad != 0) {
        TryLoadOverlayUnlessNone(gRowFifteenOverlayEntries[flaggedColumn].mOverlayId);
        if (gRowFifteenOverlayEntries[flaggedColumn].mFileBufferSetupFunction != NULL) {
            SetFileBufferToOverlayArray();
        }
    } else {
        DecrementOverlayCountUnlessNone(gRowFifteenOverlayEntries[flaggedColumn].mOverlayId);
    }
}
