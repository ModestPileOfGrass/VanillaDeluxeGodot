#include "model_material_set.h"
#include "render_object_resources_5.h"
#include "linked_list_ops.h"

void CombineOrClearAllMaterialFlags(NNSG3dResMdl *a, s32 b, u16 c) {
    u32 n = a->mInfo.mNumMat;
    u32 i;
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, a, a->mOfsMat);

    for (i = 0; i < n; i++) {
        NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
        Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * i);
        NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
        if (b != 0) {
            m->mFlag |= c;
        } else {
            m->mFlag &= ~c;
        }
    }
}

void CombineOrClearPolyAttrMasks(NNSG3dResMdl *a, s32 b, u32 c) {
    u32 n = a->mInfo.mNumMat;
    u32 i;
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, a, a->mOfsMat);

    for (i = 0; i < n; i++) {
        NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
        Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * i);
        NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
        if (b != 0) {
            m->mPolyAttrMask |= c;
        } else {
            m->mPolyAttrMask &= ~c;
        }
    }
}

void NNS_G3dMdlSetMdlDiff(NNSG3dResMdl *mdl, s32 matId, u32 color) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mDiffAmb = (m->mDiffAmb & -0x8000) | color;
}

void NNS_G3dMdlSetMdlAmb(NNSG3dResMdl *mdl, s32 matId, u32 color) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mDiffAmb = (m->mDiffAmb & 0x8000ffff) | (color << 16);
}

void NNS_G3dMdlSetMdlEmi(NNSG3dResMdl *mdl, s32 matId, u32 color) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mSpecEmi = (m->mSpecEmi & 0x8000ffff) | (color << 16);
}

void NNS_G3dMdlSetMdlLightEnableFlag(NNSG3dResMdl *mdl, s32 matId, u32 light) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mPolyAttr = (m->mPolyAttr & ~0xf) | light;
}

void NNS_G3dMdlSetMdlPolygonMode(NNSG3dResMdl *mdl, s32 matId, u32 polyMode) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mPolyAttr = (m->mPolyAttr & ~0x30) | (polyMode << 4);
}

void NNS_G3dMdlSetMdlPolygonID(NNSG3dResMdl *mdl, s32 matId, u32 polygonId) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mPolyAttr = (m->mPolyAttr & ~0x3f000000) | (polygonId << 24);
}

void NNS_G3dMdlSetMdlAlpha(NNSG3dResMdl *mdl, s32 matId, u32 alpha) {
    NNSG3dResMat *p = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
    Unk0205a094E *e = PTR_AT(Unk0205a094E, d, d->mSizeUnit * matId);
    NNSG3dResMatData *m = PTR_AT(NNSG3dResMatData, p, e->mUnk_04);
    m->mPolyAttr = (m->mPolyAttr & ~0x1f0000) | (alpha << 16);
}

void NNS_G3dMdlSetMdlFogEnableFlag(NNSG3dResMdl *mdl, u32 matId, s32 flag) {
    NNSG3dResMat *mat;
    NNSG3dResDictEntryHeader *entries;
    NNSG3dResMatData *data;

    mat = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
    entries = PTR_AT(NNSG3dResDictEntryHeader, &mat->mDict, mat->mDict.mOfsEntry);
    data = PTR_AT(NNSG3dResMatData, mat,
                      PTR_AT(NNSG3dResDictEntryHeader, entries, entries->mSizeUnit * matId)->mUnk_04);
    if (flag != 0) {
        data->mPolyAttr |= POLYATTR_FOG_BIT;
    } else {
        data->mPolyAttr &= ~POLYATTR_FOG_BIT;
    }
}
