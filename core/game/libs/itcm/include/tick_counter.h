#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk01ffa9a0 {
    /* 00 */ u16 mUnk_00;
    /* 04 */ u64 mUnk_04;
} Unk01ffa9a0;

u64 OS_GetTick(void);

#ifdef __cplusplus
}
#endif
