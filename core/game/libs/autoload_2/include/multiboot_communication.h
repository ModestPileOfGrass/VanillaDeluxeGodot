#pragma once

#include "wireless_link_control.h"
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02078f50E {
    /* 000 */ u8 pad_0[0xc0];
    /* 0c0 */ WirelessMessage mUnk_c0;
    /* 178 */ u8 pad_178[8];
} Unk02078f50E;

typedef struct ScanParam {
    /* 00 */ u8 *mScanBuf;
    /* 04 */ u16 mChannel;
    /* 06 */ u16 mMaxChannelTime;
    /* 08 */ u8 mUnk_08;
    /* 09 */ u8 mUnk_09;
    /* 0a */ u8 mUnk_0a;
    /* 0b */ u8 mUnk_0b;
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mUnk_0d;
    /* 0e */ u8 mReserved[18];
} ScanParam;

extern u16 mbi_life_table_no;
extern u16 mbi_life_cam;
extern u16 mbi_life_mp;
extern u16 mbi_life_frame;
extern u16 *gMultibootGameNameCursor;

void MBi_ChildCallback(WirelessMessage *result);

#ifdef __cplusplus
}
#endif
