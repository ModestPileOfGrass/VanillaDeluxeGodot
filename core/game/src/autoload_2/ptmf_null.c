#include "types.h"

typedef struct PTMF {
    /* 00 */ void *mFunc;
    /* 04 */ s32 mAdjust;
} PTMF;

#pragma explicit_zero_data on
PTMF __ptmf_null = {0, 0};
#pragma explicit_zero_data off
