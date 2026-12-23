#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void OSi_UnlockVram(u16 bank, u16 lockId);
void OSi_InitVramExclusive(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Filled by OS_GetLowEntropyData.
typedef struct LowEntropyData {
    /* 00 */ u32 mTickAndVcount;
    /* 04 */ u32 mMacAddressAndTickOverflow;
    /* 08 */ u32 mTickOverflowMacAddressVblankAndGxStat;
    /* 0c */ u32 mRealTimeClockFirstWord;
    /* 10 */ u32 mClockSecond;
    /* 14 */ u32 mMicrophone;
    /* 18 */ u32 mTouchPanel;
    /* 1c */ u32 mWmRssiPoolAndButtons;
} LowEntropyData;

void OS_GetLowEntropyData(LowEntropyData *buffer);

#ifdef __cplusplus
}
#endif
