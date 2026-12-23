#include "animation_lookup.h"
#include "linked_list_ops.h"

static inline void *func_0205a390_inline5(NNSG3dResDict *a, u32 i) {
    NNSG3dResDictEntryHeader *e = PTR_AT(NNSG3dResDictEntryHeader, a, a->mOfsEntry);
    return e->mData + e->mSizeUnit * i;
}

static inline void *func_0205a390_inline4(const NNSG3dResDict *a, u32 i) {
    NNSG3dResDictEntryHeader *e = PTR_AT(NNSG3dResDictEntryHeader, a, a->mOfsEntry);
    return e->mData + e->mSizeUnit * i;
}

static inline NNSG3dResDictEntryHeader *func_0205a390_inline1(NNSG3dResDict *a) {
    return PTR_AT(NNSG3dResDictEntryHeader, a, a->mOfsEntry);
}
static inline Unk0205a390K *func_0205a390_inline2(NNSG3dResDict *a, u32 i) {
    NNSG3dResDictEntryHeader *e = func_0205a390_inline1(a);
    return PTR_AT(Unk0205a390K, e, e->mOfsName) + i;
}
static inline u32 func_0205a390_inline3(const NNSG3dResDict *a) {
    return a->mNumEntry;
}
void *NNS_G3dGetResDataByName(NNSG3dResDict *dict, Unk0205a390K *name) {
    if (func_0205a390_inline3(dict) < 16) {
        u32 i;
        u32 w0 = name->mUnk_00;
        u32 w1 = name->mUnk_04;
        u32 w2 = name->mUnk_08;
        u32 w3 = name->mUnk_0c;
        for (i = 0; i < func_0205a390_inline3(dict); i++) {
            Unk0205a390K *p = func_0205a390_inline2(dict, i);
            if (p->mUnk_00 == w0 && p->mUnk_04 == w1 && p->mUnk_08 == w2 && p->mUnk_0c == w3) {
                return func_0205a390_inline4(dict, i);
            }
        }
    } else {
        NNSG3dResDictTreeNode *t = dict->mNode;
        NNSG3dResDictTreeNode *p;
        NNSG3dResDictTreeNode *q;

        if (t[0].mIdxLeft != 0) {
            p = t;
            q = &t[t[0].mIdxLeft];
            while (p->mRefBit > q->mRefBit) {
                u32 bit = ((const u32 *) name)[q->mRefBit >> 5] >> (q->mRefBit & 31) & 1;
                p = q;
                q = &t[(&p->mIdxLeft)[bit]];
            }
            {
                u32 i = q->mIdxEntry;
                Unk0205a390K *k = func_0205a390_inline2(dict, i);
                if (k->mUnk_00 == name->mUnk_00 && k->mUnk_04 == name->mUnk_04 && k->mUnk_08 == name->mUnk_08 &&
                    k->mUnk_0c == name->mUnk_0c) {
                    return func_0205a390_inline5(dict, i);
                }
            }
        }
    }
    return 0;
}

s32 NNS_G3dGetResDictIdxByName(NNSG3dResDict *dict, const Unk0205a390K *name) {
    if (func_0205a390_inline3(dict) < 16) {
        u32 i;
        u32 w0 = name->mUnk_00;
        u32 w1 = name->mUnk_04;
        u32 w2 = name->mUnk_08;
        u32 w3 = name->mUnk_0c;
        for (i = 0; i < func_0205a390_inline3(dict); i++) {
            Unk0205a390K *p = func_0205a390_inline2(dict, i);
            if (p->mUnk_00 == w0 && p->mUnk_04 == w1 && p->mUnk_08 == w2 && p->mUnk_0c == w3) {
                return i;
            }
        }
    } else {
        NNSG3dResDictTreeNode *t = dict->mNode;
        NNSG3dResDictTreeNode *p;
        NNSG3dResDictTreeNode *q;

        if (t[0].mIdxLeft != 0) {
            p = t;
            q = &t[t[0].mIdxLeft];
            while (p->mRefBit > q->mRefBit) {
                u32 bit = ((const u32 *) name)[q->mRefBit >> 5] >> (q->mRefBit & 31) & 1;
                p = q;
                q = &t[(&p->mIdxLeft)[bit]];
            }
            {
                Unk0205a390K *k = func_0205a390_inline2(dict, q->mIdxEntry);
                if (k->mUnk_00 == name->mUnk_00 && k->mUnk_04 == name->mUnk_04 && k->mUnk_08 == name->mUnk_08 &&
                    k->mUnk_0c == name->mUnk_0c) {
                    return q->mIdxEntry;
                }
            }
        }
    }
    return -1;
}
