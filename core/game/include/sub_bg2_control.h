#pragma once

#include "types.h"

union SubBg2Control {
    u16 mRaw;
    struct {
        u16 mUnk_00 : 2;
        u16 mUnk_02 : 4;
        u16 mUnk_06 : 1;
        u16 mUnk_07 : 1;
        u16 mUnk_08 : 5;
        u16 mUnk_0d : 1;
        u16 mUnk_0e : 2;
    };
};
