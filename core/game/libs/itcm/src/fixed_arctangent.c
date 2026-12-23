#include "fixed_arctangent.h"
#include "fixed_vector_math_3.h"

u16 FX_Atan2Idx(s32 y, s32 x) {
    s32 c;
    s32 d;
    s32 e;
    s32 f;

    if (y > 0) {
        if (x > 0) {
            if (x > y) {
                c = y;
                d = 0;
                e = 1;
            } else if (x < y) {
                c = x;
                x = y;
                d = 0x4000;
                e = 0;
            } else {
                return 0x2000;
            }
        } else if (x < 0) {
            x = -x;
            if (x < y) {
                c = x;
                x = y;
                d = 0x4000;
                e = 1;
            } else if (x > y) {
                c = y;
                d = 0x8000;
                e = 0;
            } else {
                return 0x6000;
            }
        } else {
            return 0x4000;
        }
    } else if (y < 0) {
        f = -y;
        if (x < 0) {
            x = -x;
            if (x > f) {
                d = -0x8000;
                c = f;
                e = 1;
            } else if (x < f) {
                c = x;
                x = f;
                d = -0x4000;
                e = 0;
            } else {
                return 0xa000;
            }
        } else if (x > 0) {
            if (x < f) {
                c = x;
                x = f;
                d = -0x4000;
                e = 1;
            } else if (x > f) {
                d = 0;
                c = f;
                e = 0;
            } else {
                return 0xe000;
            }
        } else {
            return 0xc000;
        }
    } else {
        if (x >= 0) {
            return 0;
        }
        return 0x8000;
    }
    if (x == 0) {
        return 0;
    }
    if (e != 0) {
        return d + FX_AtanIdxTable_[FX_Div(c, x) >> 5];
    }
    return d - FX_AtanIdxTable_[FX_Div(c, x) >> 5];
}
