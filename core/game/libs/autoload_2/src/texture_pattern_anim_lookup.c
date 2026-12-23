#include "texture_pattern_anim_lookup.h"
#include "linked_list_ops.h"
#include "model_material_set.h"

const u32 *NNSi_G3dGetTexPatAnmTexNameByIdx(const NNSG3dResTexPatAnm *pPatAnm, u8 texIdx) {
    return (const u32 *) ((const u8 *) pPatAnm + pPatAnm->mOfsTexName + (texIdx << 4));
}

const u32 *NNSi_G3dGetTexPatAnmPlttNameByIdx(const NNSG3dResTexPatAnm *pPatAnm, u8 plttIdx) {
    return (const u32 *) ((const u8 *) pPatAnm + pPatAnm->mOfsPlttName + (plttIdx << 4));
}

NNSG3dResTexPatAnmFV *NNSi_G3dGetTexPatAnmFV(void *pPatAnm, u32 idx, u32 frame) {
    NNSG3dResDictTexPatAnmData *d = NNSi_G3dGetTexPatAnmDataByIdx(pPatAnm, idx);
    NNSG3dResTexPatAnmFV *e = pPatAnm + d->mOffset;
    u32 i = (d->mRatioDataFrame * frame) >> 12;

    while (i != 0 && e[i].mIdxFrame >= frame) {
        i--;
    }
    while (i + 1 < d->mNumFV && (e + i)[1].mIdxFrame <= frame) {
        i++;
    }
    return &e[i];
}

NNSG3dResDictTexPatAnmData *NNSi_G3dGetTexPatAnmDataByIdx(const NNSG3dResTexPatAnm *pPatAnm, u32 idx) {
    NNSG3dResDictEntryHeader *entry;

    entry = PTR_AT(NNSG3dResDictEntryHeader, &pPatAnm->mDict, pPatAnm->mDict.mOfsEntry);
    return (NNSG3dResDictTexPatAnmData *) (entry->mData + entry->mSizeUnit * idx);
}
