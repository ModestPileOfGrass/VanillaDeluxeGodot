#include "callback_stream_run.h"
#include "swi_runtime_support_3.h"
#include "swi_runtime_support_4.h"
#include "type_string_match_and_global_object_register.h"

static inline u8 *func_0207eeb4_inline(u8 *p, u32 *v) {
    *v = p[0] | p[1] << 8 | p[2] << 16 | p[3] << 24;
    return p + 4;
}

void RunCodeStreamCallbacks(Unk0207e614 *a, Unk0207e614F *b, u8 *c) {
    u32 n2;
    u32 v;
    s32 z;
    u32 x8;
    u32 x12;
    u32 x16;
    u32 x20;
    u32 x24;
    u32 x28;
    u32 x32;
    u32 x36;
    u32 x40;
    u32 x44;
    u32 x48;
    u32 x52;
    u32 x56;
    u32 x60;
    u32 x64;
    u32 x68;
    u32 x72;
    u32 x76;
    u32 x80;
    u32 x84;
    u32 x88;
    u32 x92;
    u32 x96;
    u32 x100;
    u32 x104;
    u32 x108;
    u32 x112;
    u32 x116;
    u32 x120;
    u32 x124;
    u32 x128;
    volatile u32 x132;
    u32 x136;
    u32 x140;
    u32 x144;
    u32 x148;
    u32 x152;
    u32 x156;
    u32 x160;
    u32 x164;
    u8 *r;
    u32 n;
    u32 w;
    u32 y;
    u32 q;
    u32 m;
    u32 q2;
    s32 i2;
    s32 i3;
    s32 i;
    void (*f)(u32, s32);
    void (*g)(u32, u32);
    u8 hd;

#pragma exception_terminate

    z = 0;
    for (;;) {
        if (b->mUnk_08 == 0) {
            FindExceptionRecordForAddress(RestoreFrameRegistersFromStack(a, b), b);
            if (b->mUnk_04 == 0) {
                CTRDG_EraseAgbFlashChip();
            }
            ParseExceptionFrameRecord(a, b);
            if (b->mUnk_08 == 0) {
                continue;
            }
        }
        hd = *b->mUnk_08;
        switch (hd & 0x1f) {
            case 1:
                ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x8);
                b->mUnk_08 = b->mUnk_08 + x8;
                break;
            case 2:
                r = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x12);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) v;
                f(a->mUnk_18 + x12, -1);
                b->mUnk_08 = r;
                break;
            case 3: {
                s32 k = hd & 0x40;

                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x16), &x20);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (k != 0 ? v : v);
                if ((k != 0 ? (u8) a->mUnk_1c.mUnk_00[x16] : *(u8 *) (a->mUnk_18 + x16)) != 0) {
                    f(a->mUnk_18 + x20, -1);
                }
                b->mUnk_08 = r;
            } break;
            case 4:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x24);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i != 0 ? v : v);
                f(i != 0 ? a->mUnk_1c.mUnk_00[x24] : *(u32 *) (a->mUnk_18 + x24), -1);
                b->mUnk_08 = r;
                break;
            case 5:
                r = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x28);
                r = ReadUnsignedVariableLengthValue(r, &x32);
                r = ReadUnsignedVariableLengthValue(r, &x36);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (hd != 0 ? v : v);
                q = a->mUnk_18 + x28;
                n = x32;
                q += n * x36;
                for (; n != 0; n--) {
                    q -= x36;
                    f(q, -1);
                }
                b->mUnk_08 = r;
                break;
            case 6:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x40), &x44);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i != 0 ? v : v);
                m = i != 0 ? a->mUnk_1c.mUnk_00[x40] : *(u32 *) (a->mUnk_18 + x40);
                f(m + x44, z);
                b->mUnk_08 = r;
                break;
            case 7:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x48), &x52);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i != 0 ? v : v);
                m = i != 0 ? a->mUnk_1c.mUnk_00[x48] : *(u32 *) (a->mUnk_18 + x48);
                f(m + x52, -1);
                b->mUnk_08 = r;
                break;
            case 8:
                i2 = hd & 0x20;
                r = ReadSignedVariableLengthValue(
                    ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x56), &x60), &x64);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i2 != 0 ? v : v);
                if (((hd & 0x40) != 0 ? (s16) a->mUnk_1c.mUnk_00[x56] : *(s16 *) (a->mUnk_18 + x56)) != 0) {
                    m = i2 != 0 ? a->mUnk_1c.mUnk_00[x60] : *(u32 *) (a->mUnk_18 + x60);
                    f(m + x64, -1);
                }
                b->mUnk_08 = r;
                break;
            case 9:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x68), &x72);
                r = ReadUnsignedVariableLengthValue(ReadUnsignedVariableLengthValue(r, &x76), &x80);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i != 0 ? v : v);
                if (i != 0) {
                    m = a->mUnk_1c.mUnk_00[x68];
                    q = m + x72;
                } else {
                    m = *(u32 *) (a->mUnk_18 + x68);
                    q = m + x72;
                }
                n2 = x76;
                q = n2 * x80 + q;
                for (; n2 != 0; n2--) {
                    q -= x80;
                    f(q, -1);
                }
                b->mUnk_08 = r;
                break;
            case 10:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x84);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i != 0 ? v : v);
                ((void (*)(u32)) f)(i != 0 ? a->mUnk_1c.mUnk_00[x84] : *(u32 *) (a->mUnk_18 + x84));
                b->mUnk_08 = r;
                break;
            case 11:
                i3 = hd & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x88), &x92);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i3 != 0 ? v : v);
                if (((hd & 0x40) != 0 ? (u8) a->mUnk_1c.mUnk_00[x88] : *(u8 *) (a->mUnk_18 + x88)) != 0) {
                    ((void (*)(u32)) f)(i3 != 0 ? a->mUnk_1c.mUnk_00[x92] : *(u32 *) (a->mUnk_18 + x92));
                }
                b->mUnk_08 = r;
                break;
            case 12:
                if (c == b->mUnk_08) {
                    return;
                }
                r = ReadUnsignedVariableLengthValue(b->mUnk_08 + 5, &x96);
                b->mUnk_08 = ReadSignedVariableLengthValue(r, &x100);
                break;
            case 13: {
                Unk0207e74cR *t;

                r = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x104);
                t = (Unk0207e74cR *) (a->mUnk_18 + x104);
                if (t->mUnk_08 != 0) {
                    if (a->mUnk_04 == (u32) t->mUnk_00) {
                        a->mUnk_08 = (u32) t->mUnk_08;
                    } else {
                        t->mUnk_08(t->mUnk_00, -1);
                    }
                }
                b->mUnk_08 = r;
            } break;
            case 15:
                if (c == b->mUnk_08) {
                    return;
                }
                r = ReadUnsignedVariableLengthValue(b->mUnk_08 + 1, &x108);
                r = ReadUnsignedVariableLengthValue(r, &x112);
                b->mUnk_08 = ReadSignedVariableLengthValue(r, &x116) + (x108 << 2);
                break;
            case 16:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x120), &x124);
                x132 = r[0] | r[1] << 8 | r[2] << 16 | r[3] << 24;
                r = r + 4;
                r = ReadSignedVariableLengthValue(r, &x128);
                r = func_0207eeb4_inline(r, &v);
                g = (void (*)(u32, u32)) (i != 0 ? v : v);
                m = i != 0 ? a->mUnk_1c.mUnk_00[x120] : *(u32 *) (a->mUnk_18 + x120);
                g(m + x124, x132 + x128);
                b->mUnk_08 = r;
                break;
            case 17:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x136), &x144);
                q2 = *r++ & 0x20;
                r = ReadSignedVariableLengthValue(ReadSignedVariableLengthValue(r, &x140), &x148);
                r = func_0207eeb4_inline(r, &v);
                g = (void (*)(u32, u32)) (i != 0 ? v : v);
                m = i != 0 ? a->mUnk_1c.mUnk_00[x136] : *(u32 *) (a->mUnk_18 + x136);
                n = q2 != 0 ? a->mUnk_1c.mUnk_00[x140] : *(u32 *) (a->mUnk_18 + x140);
                g(m + x144, n + x148);
                b->mUnk_08 = r;
                break;
            case 18:
                i = hd & 0x20;
                r = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x152);
                y = *r++ & 0x20;
                r = ReadUnsignedVariableLengthValue(ReadSignedVariableLengthValue(r, &x156), &x160);
                r = func_0207eeb4_inline(r, &v);
                f = (void (*)(u32, s32)) (i != 0 ? v : v);
                if (i != 0) {
                    m = a->mUnk_1c.mUnk_00[x152];
                } else {
                    m = *(u32 *) (a->mUnk_18 + x152);
                }
                n = y != 0 ? a->mUnk_1c.mUnk_00[x156] : *(u32 *) (a->mUnk_18 + x156);
                m = m + n;
                w = n / x160;
                for (; w != 0; w--) {
                    m -= x160;
                    f(m, -1);
                }
                b->mUnk_08 = r;
                break;
            case 19:
                b->mUnk_08 = ReadSignedVariableLengthValue(b->mUnk_08 + 1, &x164);
                break;
            default:
                CTRDG_EraseAgbFlashChip();
                break;
        }
        if ((hd & 0x80) != 0) {
            b->mUnk_08 = (u8 *) z;
        }
    }
}
