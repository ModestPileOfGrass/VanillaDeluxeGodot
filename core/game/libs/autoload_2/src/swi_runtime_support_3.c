#include "swi_runtime_support_3.h"
#include "callback_stream_run.h"
#include "restore_registers_and_rethrow.h"
#include "swi_runtime_support_4.h"
#include "type_string_match_and_global_object_register.h"
#include "swi_calls_and_byte_io.h"

u32 ScanCodesUntilThirteenAndFillRecord(Unk0207e614 *a, Unk0207e614F *b) {
    Unk0207f730 t;
    u32 x;
    u32 *p;
    u32 q;
    s32 y;
    u8 op;

    t.mUnk_00.mUnk_00 = b->mUnk_00;
    t.mUnk_00.mUnk_04 = b->mUnk_04;
    t.mUnk_00.mUnk_08 = b->mUnk_08;
    t.mUnk_00.mUnk_0c = b->mUnk_0c;
    t.mUnk_00.mUnk_10 = b->mUnk_10;
    t.mUnk_00.mUnk_14 = b->mUnk_14;
    t.mUnk_18.mUnk_00 = a->mUnk_00;
    t.mUnk_18.mUnk_04 = a->mUnk_04;
    t.mUnk_18.mUnk_08 = a->mUnk_08;
    t.mUnk_18.mUnk_0c = a->mUnk_0c;
    t.mUnk_18.mUnk_10 = a->mUnk_10;
    t.mUnk_18.mUnk_14 = a->mUnk_14;
    t.mUnk_18.mUnk_18 = a->mUnk_18;
    t.mUnk_18.mUnk_1c = a->mUnk_1c;
    op = GetCurrentCode(&t);
    for (;;) {
        switch (op) {
        case 13:
            goto L;
        case 1:
        case 14:
        default:
            CTRDG_EraseAgbFlashChip();
            goto L;
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 15:
        case 16:
        case 17:
        case 18:
            break;
        }
        op = AdvanceToNextCode(&t);
    }
L:
    ReadSignedVariableLengthValue(t.mUnk_00.mUnk_08 + 1, &x);
    q = t.mUnk_18.mUnk_18;
    y = x;
    p = (u32 *) (q + y);
    a->mUnk_00 = p[1];
    a->mUnk_04 = *(u32 *) (q + y);
    a->mUnk_08 = 0;
    a->mUnk_0c = (u32) p;
    return (u32) p;
}

s32 MatchAnyEncodedTypeInList(u32 a, u32 *b) {
    u8 *p;
    u32 i;
    u32 s[2];

    p = (u8 *) b[3];
    for (i = 0; i < b[0]; i++, p += 4) {
        s[0] = p[0] | p[1] << 8 | p[2] << 16 | p[3] << 24;
        if (MatchEncodedTypeStrings((const u8 *)a, (const u8 *)s[0], &s[1]) != 0) {
            return 1;
        }
    }
    return 0;
}

void RunCodeStreamStoreRecordAndJump(Unk0207e614 *a, Unk0207e614F *b, u32 *c, u32 d) {
    Unk0207e74cP *t;

#pragma exception_terminate

    RunCodeStreamCallbacks(a, b, (u8 *) d);
    t = (Unk0207e74cP *) (a->mUnk_18 + c[2]);
    t->mUnk_00 = a->mUnk_04;
    t->mUnk_04 = a->mUnk_00;
    t->mUnk_08 = a->mUnk_08;
    t->mUnk_14 = d;
    RestoreSavedRegistersAndJump(a, b, b->mUnk_00 + c[1]);
}

u8 *FindCodeMatchingTypeString(Unk0207e614 *a, Unk0207e614F *b, u32 *c) {
    Unk0207f730 t;
    u32 w[3];
    u32 s[4];
    u8 *p;
    u8 op;
    u32 d;
    t.mUnk_00.mUnk_00 = b->mUnk_00;
    t.mUnk_00.mUnk_04 = b->mUnk_04;
    t.mUnk_00.mUnk_08 = b->mUnk_08;
    t.mUnk_00.mUnk_0c = b->mUnk_0c;
    t.mUnk_00.mUnk_10 = b->mUnk_10;
    t.mUnk_00.mUnk_14 = b->mUnk_14;
    t.mUnk_18.mUnk_00 = a->mUnk_00;
    t.mUnk_18.mUnk_04 = a->mUnk_04;
    t.mUnk_18.mUnk_08 = a->mUnk_08;
    t.mUnk_18.mUnk_0c = a->mUnk_0c;
    t.mUnk_18.mUnk_10 = a->mUnk_10;
    t.mUnk_18.mUnk_14 = a->mUnk_14;
    t.mUnk_18.mUnk_18 = a->mUnk_18;
    t.mUnk_18.mUnk_1c = a->mUnk_1c;
    op = GetCurrentCode(&t);
    for (;;) {
        switch (op) {
            case 12:
                p = t.mUnk_00.mUnk_08;
                w[0] = p[1] | p[2] << 8 | p[3] << 16 | p[4] << 24;
                ReadSignedVariableLengthValue(ReadUnsignedVariableLengthValue(p + 5, &w[1]), &w[2]);
                d = w[0];
                if (MatchEncodedTypeStrings((const u8 *) a->mUnk_00, (const u8 *) d, c) != 0) {
                    goto L;
                }
                d = (s32) d;
                break;

            case 15:
                p = ReadUnsignedVariableLengthValue(t.mUnk_00.mUnk_08 + 1, &s[0]);
                p = ReadUnsignedVariableLengthValue(p, &s[1]);
                s[3] = (u32) ReadSignedVariableLengthValue(p, &s[2]);
                if (MatchAnyEncodedTypeInList(a->mUnk_00, s) == 0) {
                    RunCodeStreamStoreRecordAndJump(a, b, s, (u32) t.mUnk_00.mUnk_08);
                }
                break;

            case 1:

            case 14:

            default:
                CTRDG_EraseAgbFlashChip();
                goto L;

            case 0:

            case 2:

            case 3:

            case 4:

            case 5:

            case 6:

            case 7:

            case 8:

            case 9:

            case 10:

            case 11:

            case 13:

            case 16:

            case 17:

            case 18:

            case 19:
                break;
        }

        op = AdvanceToNextCode(&t);
    }

L:
    return t.mUnk_00.mUnk_08;
}

void StoreObjectRecordAtFrameOffset(Unk0207e614 *a, s32 b, s32 c) {
    Unk0207e74cP *t;

    t = (Unk0207e74cP *) (a->mUnk_18 + b);
    t->mUnk_00 = a->mUnk_04;
    t->mUnk_04 = a->mUnk_00;
    t->mUnk_08 = a->mUnk_08;
    if (*(u8 *) a->mUnk_00 != 0x2a) {
        t->mUnk_0c = a->mUnk_04 + c;
        return;
    }
    t->mUnk_0c = (u32) &t->mUnk_10;
    t->mUnk_10 = *(u32 *) a->mUnk_04 + c;
}

void ContinueRethrowFromSavedFrame(Unk0207e614 *a) {
    Unk0207e614F f;
    u32 x;
    u32 s[3];
    u8 *p;

    FindExceptionRecordForAddress(a->mUnk_10, &f);
    if (f.mUnk_04 == 0) {
        CTRDG_EraseAgbFlashChip();
    }
    ParseExceptionFrameRecord(a, &f);
    if (a->mUnk_00 != 0) {
        a->mUnk_0c = 0;
    } else {
        a->mUnk_0c = ScanCodesUntilThirteenAndFillRecord(a, &f);
    }
    p = FindCodeMatchingTypeString(a, &f, &x);
    s[0] = p[1] | p[2] << 8 | p[3] << 16 | p[4] << 24;
    ReadSignedVariableLengthValue(ReadUnsignedVariableLengthValue(p + 5, &s[1]), &s[2]);
    RunCodeStreamCallbacks(a, &f, p);
    StoreObjectRecordAtFrameOffset(a, s[2], x);
    RestoreSavedRegistersAndJump(a, &f, f.mUnk_00 + s[1]);
}

void __end__catch(Unk0207e74cR *a) {
    void (*f)(void *a, s32 b);

    if (a->mUnk_00 == 0) {
        return;
    }
    f = a->mUnk_08;
    if (f == 0) {
        return;
    }
    f(a->mUnk_00, -1);
}

u8 *ReadSignedVariableLengthValue(u8 *a, u32 *b) {
    s32 c;
    s32 d;
    s32 e;

    c = (s8) a[0];
    if ((c & 1) == 0) {
        *b = c >> 1;
        return a + 1;
    }
    d = a[1];
    if ((c & 2) == 0) {
        *b = d | (c >> 2) << 8;
        return a + 2;
    }
    e = a[2];
    if ((c & 4) == 0) {
        *b = (c >> 3) << 16 | d << 8 | e;
        return a + 3;
    }
    *b = (c >> 3) << 24 | d << 16 | e << 8 | a[3];
    return a + 4;
}

u8 *ReadUnsignedVariableLengthValue(u8 *a, u32 *b) {
    u32 c;
    u32 d;
    u32 e;

    c = a[0];
    if ((c & 1) == 0) {
        *b = c >> 1;
        return a + 1;
    }
    d = a[1];
    if ((c & 2) == 0) {
        *b = d | (c >> 2) << 8;
        return a + 2;
    }
    e = a[2];
    if ((c & 4) == 0) {
        *b = (c >> 3) << 16 | d << 8 | e;
        return a + 3;
    }
    *b = (c >> 3) << 24 | d << 16 | e << 8 | a[3];
    return a + 4;
}

s32 SwiReadBytes(s32 fileHandle, u8 *buffer, u32 *countPtr) {
    u32 i;
    u32 n;

    n = *countPtr;
    for (i = 0; i < n; i++) {
        buffer[i] = SwiReadByte();
        if (buffer[i] == 13 || buffer[i] == 10) {
            *countPtr = i + 1;
            break;
        }
    }
    return 0;
}

s32 SwiWriteBytes(s32 fileHandle, const u8 *buffer, const u32 *countPtr, u32) {
    u32 i;
    u32 n;

    n = *countPtr;
    for (i = 0; i < n; i++) {
        SwiWriteByte(buffer + i);
    }
    return 0;
}

s32 SwiCloseFile(void) {
    return 0;
}
