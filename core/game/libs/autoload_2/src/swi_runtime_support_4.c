#include "swi_runtime_support_4.h"
#include "exception_table_find.h"
#include "exception_record_header_skip.h"
#include "swi_runtime_support_3.h"

extern void CTRDG_EraseAgbFlashChip(void);

typedef struct Unk0207fc54 {
    /* 00 */ struct Unk0207fc54 *mUnk_00;
    /* 04 */ void (*mUnk_04)(void *a, s32 b);
    /* 08 */ void *mUnk_08;
} Unk0207fc54;

extern Unk0207fc54 *gGlobalDestructorChain;
extern void (*__sinit__[])(void);

void __call_static_initializers(void) {
    void (**p)(void);

    for (p = __sinit__; p != 0 && *p != 0; p++) {
        (*p)();
    }
}

void RunListNodeCallbacks(void) {
    Unk0207fc54 *p;

    while ((p = gGlobalDestructorChain) != 0) {
        gGlobalDestructorChain = p->mUnk_00;
        p->mUnk_04(p->mUnk_08, -1);
    }
}

Unk0207e614E *FindRecordCoveringAddress(Unk0207e614E *a, s32 b, u32 c) {
    s32 lo;
    s32 hi;
    s32 m;
    Unk0207e614E *e;

    lo = 0;
    hi = b - 1;
    while (lo <= hi) {
        m = (lo + hi) >> 1;
        e = &a[m];
        if (c < e->mUnk_00) {
            hi = m - 1;
        } else if (c > e->mUnk_00 + (e->mUnk_04 & ~1)) {
            lo = m + 1;
        } else {
            return e;
        }
    }
    return 0;
}

void FindExceptionRecordForAddress(u32 a, Unk0207e614F *b) {
    u32 c;
    u32 d;
    u32 e[3];
    u32 f;
    Unk0207e614E *p;
    u8 *q;

    b->mUnk_04 = 0;
    b->mUnk_08 = 0;
    if (__FindExceptionTable(b, a) == 0) {
        return;
    }
    p = FindRecordCoveringAddress(b->mUnk_0c, b->mUnk_10 - b->mUnk_0c, a);
    if (p == 0) {
        return;
    }
    if ((p->mUnk_04 & 1) != 0) {
        b->mUnk_04 = (u8 *) &p->mUnk_08;
    } else {
        b->mUnk_04 = (u8 *) p->mUnk_08;
    }
    b->mUnk_00 = p->mUnk_00;
    c = a - p->mUnk_00;
    q = SkipExceptionRecordHeader(b->mUnk_04);
    d = 0;
    for (;;) {
        q = ReadUnsignedVariableLengthValue(q, &e[0]);
        if (e[0] == 0) {
            return;
        }
        q = ReadUnsignedVariableLengthValue(q, &e[1]);
        q = ReadUnsignedVariableLengthValue(q, &e[2]);
        f = d + e[0];
        if (c < f) {
            return;
        }
        d = f + e[1];
        if (c <= d) {
            break;
        }
    }
    b->mUnk_08 = b->mUnk_04 + e[2];
}

u8 GetCurrentCode(Unk0207f730 *a) {
    return a->mUnk_00.mUnk_08 != 0 ? *a->mUnk_00.mUnk_08 & 0x1f : 0;
}

static inline u8 func_0207f730_inline(Unk0207f730 *a) {
    return *a->mUnk_00.mUnk_08 & 0x1f;
}

u8 AdvanceToNextCode(Unk0207f730 *a) {
    u32 s[40];
    u8 *p;
    u8 *q;
    u8 t;
    Unk0207e614 *c;

    c = &a->mUnk_18;
    for (;;) {
        p = a->mUnk_00.mUnk_08;
        if (p == 0 || (*p & 0x80) != 0) {
            FindExceptionRecordForAddress(RestoreFrameRegistersFromStack(c, &a->mUnk_00), &a->mUnk_00);
            if (a->mUnk_00.mUnk_04 == 0) {
                CTRDG_EraseAgbFlashChip();
            }
            ParseExceptionFrameRecord(c, &a->mUnk_00);
            if (a->mUnk_00.mUnk_08 == 0) {
                continue;
            }
            break;
        }
        switch (((Unk0207f730C *) p)->mUnk_00 & 0x1f) {
            case 2:
                q = ReadSignedVariableLengthValue(p + 1, &s[0]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 3:
                q = ReadSignedVariableLengthValue(p + 1, &s[1]);
                q = ReadSignedVariableLengthValue(q, &s[2]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 4:
                q = ReadSignedVariableLengthValue(p + 1, &s[3]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 5:
                q = ReadSignedVariableLengthValue(p + 1, &s[4]);
                q = ReadUnsignedVariableLengthValue(q, &s[5]);
                q = ReadUnsignedVariableLengthValue(q, &s[6]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 6:
                q = ReadSignedVariableLengthValue(p + 1, &s[7]);
                q = ReadSignedVariableLengthValue(q, &s[8]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 7:
                q = ReadSignedVariableLengthValue(p + 1, &s[9]);
                q = ReadSignedVariableLengthValue(q, &s[10]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 8:
                q = ReadSignedVariableLengthValue(p + 1, &s[11]);
                q = ReadSignedVariableLengthValue(q, &s[12]);
                q = ReadSignedVariableLengthValue(q, &s[13]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 9:
                q = ReadSignedVariableLengthValue(p + 1, &s[14]);
                q = ReadSignedVariableLengthValue(q, &s[15]);
                q = ReadUnsignedVariableLengthValue(q, &s[16]);
                q = ReadUnsignedVariableLengthValue(q, &s[17]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 10:
                q = ReadSignedVariableLengthValue(p + 1, &s[18]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 11:
                q = ReadSignedVariableLengthValue(p + 1, &s[19]);
                q = ReadSignedVariableLengthValue(q, &s[20]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 12:
                q = ReadUnsignedVariableLengthValue(p + 5, &s[21]);
                q = ReadSignedVariableLengthValue(q, &s[22]);
                a->mUnk_00.mUnk_08 = q;
                break;
            case 13:
                q = ReadSignedVariableLengthValue(p + 1, &s[23]);
                a->mUnk_00.mUnk_08 = q;
                break;
            case 15:
                q = ReadUnsignedVariableLengthValue(p + 1, &s[24]);
                q = ReadUnsignedVariableLengthValue(q, &s[25]);
                q = ReadSignedVariableLengthValue(q, &s[26]);
                a->mUnk_00.mUnk_08 = q + s[24] * 4;
                break;
            case 16:
                q = ReadSignedVariableLengthValue(p + 1, &s[27]);
                q = ReadSignedVariableLengthValue(q, &s[28]);
                s[30] = q[0] | q[1] << 8 | q[2] << 16 | q[3] << 24;
                q = ReadSignedVariableLengthValue(q + 4, &s[29]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 17:
                q = ReadSignedVariableLengthValue(p + 1, &s[31]);
                q = ReadSignedVariableLengthValue(q, &s[33]);
                q = ReadSignedVariableLengthValue(q + 1, &s[32]);
                q = ReadSignedVariableLengthValue(q, &s[34]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 18:
                q = ReadSignedVariableLengthValue(p + 1, &s[35]);
                q = ReadSignedVariableLengthValue(q + 1, &s[36]);
                q = ReadUnsignedVariableLengthValue(q, &s[37]);
                a->mUnk_00.mUnk_08 = q + 4;
                break;
            case 19:
                q = ReadSignedVariableLengthValue(p + 1, &s[38]);
                a->mUnk_00.mUnk_08 = q;
                break;
            default:
                CTRDG_EraseAgbFlashChip();
                break;
        }
        break;
    }
    while ((t = func_0207f730_inline(a)) == 1) {
        ReadSignedVariableLengthValue(*(u8 *volatile *) &a->mUnk_00.mUnk_08 + 1, &s[39]);
        a->mUnk_00.mUnk_08 += s[39];
    }
    return t;
}
