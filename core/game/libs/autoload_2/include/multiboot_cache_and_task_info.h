#pragma once

#include "types.h"
#include "thread_scheduler_2.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207a414 {
    /* 00 */ struct Unk0207a414 *mUnk_00;
    /* 04 */ u32 mUnk_04a : 1;
    /* 04 */ u32 mUnk_04b : 31;
    /* 08 */ void *mUnk_08;
    /* 0c */ void (*mUnk_0c)(void);
    /* 10 */ u8 mUnk_10[0x10];
} Unk0207a414;

typedef struct Unk02098080 {
    /* 00 */ OSThread mUnk_00;
    /* c0 */ Unk0207a414 *mUnk_c0;
    /* c4 */ Unk0207a414 mUnk_c4;
    /* e4 */ u8 mUnk_e4[4];
} Unk02098080;

typedef struct Unk0207a294E {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u8 *mUnk_08;
    /* 0c */ u32 mUnk_0c;
} Unk0207a294E;

typedef struct MBiCacheList {
    /* 00 */ u32 mLifetime;
    /* 04 */ u8 mUnk_04[0x2c];
    /* 30 */ Unk0207a294E mList[4];
} MBiCacheList;

typedef struct WMscanParam {
    /* 00 */ u8 mScanBuf[4];
    /* 04 */ u16 mChannel;
} WMscanParam;

void MBi_InitTaskThread(Unk02098080 *workerQueue, u32 totalSize);
s32 MBi_IsTaskAvailable(void);
void MBi_InitTaskInfo(void *a);
u32 MBi_IsTaskBusy(Unk0207a414 *a);
void MBi_SetTask(Unk0207a414 *a, void *b, void (*c)(void), u32 d);
void MBi_EndTaskThread(void (*a)(void));
void MBi_InitCache(void *a);
void MBi_AttachCacheBuffer(MBiCacheList *table, u32 offset, u32 size, u8 *data, u32 value);
u32 MBi_ReadFromCache(MBiCacheList *table, s32 offset, void *destination, u32 byteCount);
u32 changeScanChannel(WMscanParam *scanParams);
u32 MBi_IsSendEnabled(void);
void MBi_OnInitializeDone(void);

#ifdef __cplusplus
}
#endif
