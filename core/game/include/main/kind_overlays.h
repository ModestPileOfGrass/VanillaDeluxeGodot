#pragma once

#include "types.h"

struct OamSourceEntry;

struct RowFifteenOverlayEntry {
    /* 00 */ s32 mSetsCourseSetupFlag;
    /* 04 */ s32 mOverlayId;
    /* 08 */ void (*mFileBufferSetupFunction)(void);
};

// EndHook: gEndHook, when set, gets NotifyEndFadeRequestCleared from ClearEndFadeRequestAndNotifyHook; base body empty.
class EndHook {
public:
    EndHook();
    virtual ~EndHook();
    virtual void NotifyEndFadeRequestCleared();
};

extern s32 gZoom[];

extern const u8 gOverlayIdRowOrder[16];

extern const s32 gOverlayIdTable[16][10];

extern const RowFifteenOverlayEntry gRowFifteenOverlayEntries[10];

extern s32 (*gLoadKindOverlaysHook)(s32 kindNumber);

extern void (*gReleaseKindOverlaysHook)(s32 kindNumber);

void LoadOrReleaseOverlaysByRowValues(u8 *rowSelections, s32 shouldLoad);

void SetupKindOverlayHooks(void);

void ReleaseOverlaysForHighKind(s32 kindNumber);

s32 LoadOverlaysForHighKind(s32 kindNumber);

void ReleaseOverlaysForLowKind(s32 kindNumber);

s32 LoadOverlaysForLowKind(s32 kindNumber);

void DecrementOverlayCountUnlessNone(s32 overlayId);

BOOL TryLoadOverlayUnlessNone(s32 overlayId);

s32 GetOverlayIdForLowKind(s32 kindNumber);

s32 GetOverlayIdForHighKind(s32 kindNumber);

void NopAfterInitGlobalDefaults(void);

void UpdateEndFadeRequest(void);

void ClearEndFadeRequestAndNotifyHook(void);

BOOL SetStatusBitsIfZero(s32 loadArcGroupResult);

s32 AdvanceRandomAndSetCallerShifted(void);

u32 AdvanceRandomAndSetCaller(void);

extern u8 gEndFadeLatch;

extern u8 gEndFadeRequestBlocked;

extern OamSourceEntry gMainEntryLists[8];
