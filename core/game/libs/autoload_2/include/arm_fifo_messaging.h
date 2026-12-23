#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void PXI_Init(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Test, set or clear bit n of v.
#define TEST_BIT(v, n) (((1 << (n)) & (v)) != 0)

// The word sent through the FIFO: tag, err flag and data.
typedef union PxiWord {
    struct {
        /* 00 */ u32 mTag : 5;
        /* 00 */ u32 mErr : 1;
        /* 00 */ u32 mData : 26;
    };
    u32 mWhole;
} PxiWord;

s32 PXI_SendWordByFifo(s32 fifotag, u32 data, s32 err);
s32 PXI_IsCallbackReady(s32 fifotag, s32 proc);

#ifdef __cplusplus
}
#endif
