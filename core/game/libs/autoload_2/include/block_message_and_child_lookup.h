#pragma once

#include "types.h"

struct FSArchive;
struct FSFile;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk020494f8 {
    /* 00 */ union {
        /* 00 */ u32 w;
        struct {
            /* 00 */ u32 mUnk_0a : 4;
            /* 00 */ u32 mUnk_0b : 4;
            /* 00 */ u32 mUnk_0c : 24;
        } f;
    } mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u8 mUnk_08;
} Unk020494f8;

typedef struct Unk02049578 {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ u16 mUnk_08;
} Unk02049578;

typedef struct Unk020495e0 {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} Unk020495e0;

typedef struct Unk020496c0 {
    /* 00 */ u8 mUnk_00[0x40];
    /* 40 */ u32 mUnk_40;
    /* 44 */ u32 mUnk_44;
    /* 48 */ u32 mUnk_48;
    /* 4c */ u32 mUnk_4c;
    /* 50 */ u32 mUnk_50;
    /* 54 */ u32 mUnk_54;
    /* 58 */ u32 mUnk_58;
    /* 5c */ u32 mUnk_5c;
} Unk020496c0;

typedef struct Unk020496c0B {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} Unk020496c0B;

typedef struct Unk020496c0C {
    /* 00 */ u8 mUnk_00[0x18];
    /* 18 */ u32 mUnk_18;
    /* 1c */ u8 mUnk_1c[4];
} Unk020496c0C;

typedef struct Unk0208b838 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u16 mUnk_0c;
} Unk0208b838;

typedef struct Unk02049db4 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[8];
    /* 0a */ u8 mUnk_0a[6];
} Unk02049db4;

BOOL TrySendBlockMessage(u8 a, u16 b, u32 c, s32 d);
void ProcessSendBytesMessage(Unk02049578 *a);
u32 ReloadRomArchiveFromBlock(u32 *a);
void ReadHeaderRangesIntoBlock(FSFile *a, s32 b);
s32 ProcessRomArchiveCommand(FSFile *a, u32 b);
s32 ReloadRomArchiveWriteCallback(FSArchive *a, const void *b, u32 c, u32 d);
s32 FSi_ReadMemoryCore(FSArchive *archive, void *dst, u32 pos, u32 size);
u8 *GetChildMacAddress(u32 a);
u16 FindChildIndexByMacAddress(u8 *a);
u8 *FindChildRecord(u32 childIndex);
s32 GetChildStage(u32 childIndex);
u16 GetParentStateFieldByIndex(u32 a);
u16 GetMultiBootParentState(void);
void SetMultiBootParentState(u16 state);
void ProcessMultiBootParentState(u32 a, u32 b, Unk02049db4 *c);
void EndMultiBootIfStateFourMasksMatch(void);
void EndMultiBootToIdle(void);
void ApplyPairThreeToMask0aChildren(void);

#ifdef __cplusplus
}
#endif
