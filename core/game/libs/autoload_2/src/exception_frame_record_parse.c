#include "exception_frame_record_parse.h"
#include "swi_runtime_support_3.h"

u32 RestoreFrameRegistersFromStack(Unk0207e614 *a, Unk0207e614F *b) {
    u32 n;
    u32 *p;
    s32 i;

    n = a->mUnk_1c.mUnk_44;
    p = (u32 *) (a->mUnk_18 + n - (a->mUnk_1c.mUnk_4e != 0 ? 16 : 0));
    for (i = 15; i >= 0; i--) {
        if ((a->mUnk_1c.mUnk_4c & (1 << i)) != 0) {
            a->mUnk_1c.mUnk_00[i] = *--p;
        }
    }
    a->mUnk_14 = a->mUnk_18 + n;
    return a->mUnk_1c.mUnk_00[14];
}

void ParseExceptionFrameRecord(Unk0207e614 *a, Unk0207e614F *b) {
    u8 *p;
    u32 c;
    u32 d;
    u32 e;
    u8 *q;

    p = b->mUnk_04;
    c = *p;
    d = c & 0x40;
    a->mUnk_1c.mUnk_4f = d != 0;
    a->mUnk_1c.mUnk_4e = (c & 0x20) != 0;
    e = c & 0x80;
    a->mUnk_1c.mUnk_50 = e != 0;
    a->mUnk_1c.mUnk_4c = p[1] << 4;
    a->mUnk_1c.mUnk_4c |= 0x4000;
    q = ReadUnsignedVariableLengthValue(p + 2, &a->mUnk_1c.mUnk_44);
    if (d != 0) {
        ReadUnsignedVariableLengthValue(q, &a->mUnk_1c.mUnk_48);
    }
    if (d != 0) {
        if (e != 0) {
            a->mUnk_18 = a->mUnk_1c.mUnk_00[7];
        } else {
            a->mUnk_18 = a->mUnk_1c.mUnk_00[11];
        }
    } else {
        a->mUnk_18 = a->mUnk_14;
    }
}
