#pragma once

#include "types.h"
#include "registers.h"

static inline void WriteG3PolygonAttr(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    reg_G3_POLYGON_ATTR = a | (b << 4) | (c << 6) | f | (d << 24) | (e << 16);
}

static inline void WriteG3MtxTrans(s32 x, s32 y, s32 z) {
    reg_G3_MTX_TRANS = x;
    reg_G3_MTX_TRANS = y;
    reg_G3_MTX_TRANS = z;
}
