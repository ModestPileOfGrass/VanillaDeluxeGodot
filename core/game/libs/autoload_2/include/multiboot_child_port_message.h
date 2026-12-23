#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk020797ec {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
} Unk020797ec;

void ProcessMultiBootChildPortMessage(Unk020797ec *a);

#ifdef __cplusplus
}
#endif
