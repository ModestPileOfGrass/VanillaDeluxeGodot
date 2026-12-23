#pragma once

#include "types.h"

typedef struct WirelessMessage WirelessMessage;
#include "multiboot_parent_state_machine_2.h"

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02097edcE {
    /* 000 */ u8 mUnk_000[0x220];
    /* 220 */ u8 mUnk_220[0x138];
    /* 358 */ u8 mUnk_358;
    /* 359 */ u8 mUnk_359;
    /* 35a */ u16 mUnk_35a;
    /* 35c */ u16 mUnk_35c;
    /* 35e */ u8 mUnk_35e[15][22];
    /* 4a8 */ u8 mUnk_4a8[8];
    /* 4b0 */ u8 mUnk_4b0[2];
    /* 4b2 */ u8 mUnk_4b2;
    /* 4b3 */ u8 mUnk_4b3;
    /* 4b4 */ u8 mUnk_4b4;
    /* 4b5 */ u8 mUnk_4b5[15];
    /* 4c4 */ u8 mUnk_4c4[6];
    /* 4ca */ u8 mUnk_4ca[182];
    /* 580 */ u32 mUnk_580;
    /* 584 */ u32 mUnk_584;
    /* 588 */ u16 mUnk_588;
    /* 58a */ u16 mUnk_58a;
    /* 58c */ u16 mUnk_58c;
    /* 58e */ u8 mUnk_58e[2];
} Unk02097edcE;

typedef struct Unk02097edc {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u16 mUnk_0c;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ Unk02097edcE mUnk_10[16];
} Unk02097edc;

typedef struct SegmentBuffer {
    /* 000 */ u8 mUnk_000[32];
    /* 020 */ u32 mUnk_020;
    /* 024 */ u32 mMainEntryAddress;
    /* 028 */ u32 mMainRamRange[2];
    /* 030 */ u32 mUnk_030;
    /* 034 */ u32 mSubEntryAddress;
    /* 038 */ u32 mSubRamRange[2];
    /* 040 */ u8 mUnk_040[32];
    /* 060 */ u32 mUnk_060;
    /* 064 */ u8 mUnk_064[28];
    /* 080 */ u32 mUnk_080;
    /* 084 */ u8 mUnk_084[220];
    /* 160 */ u8 mAuthCode[136];
    /* 1e8 */ Unk02074b6cP mCacheList;
    /* 258 */ u32 mCardMapping[1];
} SegmentBuffer;

typedef struct Unk02076b84H {
    /* 00 */ u8 mUnk_00[44];
    /* 2c */ u32 mUnk_2c;
    /* 30 */ u8 mUnk_30[12];
    /* 3c */ u32 mUnk_3c;
    /* 40 */ u8 mUnk_40[32];
} Unk02076b84H;

typedef struct Unk02076718Q {
    /* 00 */ u8 mUnk_00[16];
    /* 10 */ u8 mUnk_10[4];
    /* 14 */ u32 mUnk_14;
    /* 18 */ u8 mUnk_18[48];
    /* 48 */ u8 *mUnk_48;
    /* 4c */ u8 mUnk_4c[36];
} Unk02076718Q;

typedef struct Unk02076718X {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
} Unk02076718X;

typedef struct Unk02076718L {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} Unk02076718L;

typedef struct MBiSegmentHeaderInfo {
    /* 00 */ u32 mRomSrc;
    /* 04 */ u8 *mMemSrc;
    /* 08 */ u8 *mMemDst;
    /* 0c */ u32 mLen;
} MBiSegmentHeaderInfo;

void MBi_CommParentCallback(s32 eventCode, WirelessMessage *eventData);
s32 MBi_CommChangeParentStateCallbackOnly(s32 a, s32 b, s32 c);
void MBi_CommChangeParentState(s32 child, s32 value, s32 data);
s32 MB_CommResponseRequest(s32 child, s32 pairIndex);
s32 MB_CommIsBootable(s32 a);
u8 *MB_CommGetChildUser(s32 child);
void MB_CommSetParentStateCallback(void (*a)(s32, s32, s32));
s32 IsAbleToLoad(s32 rangeIndex, u32 address, u32 size);
s32 MBi_IsAbleToRecv(s32 rangeIndex, u32 address, u32 size);
s32 MBi_get_blockinfo(Unk02074b6cO *a, Unk02074b6cA *b, u32 c, Unk02074b6cE *d);
s32 MBi_MakeBlockInfoTable(Unk02074b6cA *a, Unk02074b6cE *b);
void MBi_SetSegmentInfo(SegmentBuffer *source, u32 *kindWord, MbSegmentInfo *range, u32 *nextAddress);
void MBi_MakeDownloadFileInfo(Unk02074b6cE *record, SegmentBuffer *source);
s32 MB_RegisterFile(u8 *rangeTable, SegmentBuffer *source);
void MBi_ReadSegmentHeader(MBiSegmentHeaderInfo *segmentHeader, u32 offsetStart, u32 offsetEnd, s32 fillFlag);
s32 MB_ReadSegment(FSFile *a, SegmentBuffer *b, u32 c);
u32 MB_GetSegmentLength(FSFile *file);
u16 MBi_calc_cksum(const u16 *data, s32 byteCount);
s32 MBi_BlockHeaderEnd(s32 a, u16 b, void *c);
Unk02097edcE *MB_GetGameInfoRecvList(s32 entryIndex);
void MB_DeleteRecvGameInfoWithoutBssdesc(s32 entryIndex);
void MB_DeleteRecvGameInfo(s32 a);
void MBi_UnlockScanTarget(void);
void MBi_LockScanTarget(s32 a);
void MBi_RecvVolatBeacon(s32 entryIndex);
void MBi_RecvFixedBeacon(s32 entryIndex);
void MBi_InvalidateGameInfoBssID(u8 *a);
void MBi_CheckSeqNoVolat(s32 entryIndex);
void MBi_CheckSeqNoFixed(s32 entryIndex);

#ifdef __cplusplus
}
#endif
