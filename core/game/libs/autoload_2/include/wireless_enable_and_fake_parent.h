#pragma once

#include "types.h"
#include "wireless_link_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ParentEntry {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u8 mUnk_04[6];
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u8 mUnk_0c[32];
    /* 2c */ u16 mUnk_2c;
    /* 2e */ u16 mUnk_2e[2];
    /* 32 */ u16 mUnk_32;
    /* 34 */ u16 mUnk_34;
    /* 36 */ u16 mUnk_36;
    /* 38 */ u16 mUnk_38;
    /* 3a */ u16 mUnk_3a;
    /* 3c */ u16 mUnk_3c;
    /* 3e */ u16 mUnk_3e;
    /* 40 */ u32 mUnk_40[32];
} ParentEntry;

typedef struct Unk0208e7e0 {
    /* 000 */ u16 mUnk_000[428];
    /* 358 */ u16 mUnk_358[172];
    /* 4b0 */ u16 mUnk_4b0;
    /* 4b2 */ u8 mUnk_4b2;
    /* 4b3 */ u8 mUnk_4b3;
    /* 4b4 */ u8 mUnk_4b4;
    /* 4b5 */ u8 mUnk_4b5;
    /* 4b6 */ u8 mUnk_4b6[2];
    /* 4b8 */ u32 mUnk_4b8;
    /* 4bc */ u32 mUnk_4bc;
} Unk0208e7e0;

s32 IsWirelessEnabled(void);
BOOL TryDisableAndFinishWireless(void);
void ClearWirelessEnabledFlag(WirelessMessage *);
BOOL TryInitAndEnableWireless(void);
void SetWirelessEnabledFlag(WirelessMessage *);
BOOL IsFakeChildStateOneOfFour(void);
s32 IsFakeScanActive(void);
BOOL IsFakeChildState11(void);
BOOL TryEntryToFakeParent(void *a);
BOOL TryEndFakeScanAndFreeBuffer(void);
Unk0208e7e0 *GetFakeParentGameInfoTable(void);
ParentEntry *RefreshFakeParentTables(void);

extern ParentEntry gScannedParentEntries[4];

#ifdef __cplusplus
}
#endif
