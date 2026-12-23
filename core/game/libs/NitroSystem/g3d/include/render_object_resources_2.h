#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResDictTreeNode {
    /* 00 */ u8 mRefBit;
    /* 01 */ u8 mIdxLeft;
    /* 02 */ u8 mIdxRight;
    /* 03 */ u8 mIdxEntry;
} NNSG3dResDictTreeNode;

typedef struct NNSG3dResDict {
    /* 00 */ u8 mRevision;
    /* 01 */ u8 mNumEntry;
    /* 02 */ u16 mSizeDictBlk;
    /* 04 */ u16 mDummy_;
    /* 06 */ u16 mOfsEntry;
    /* 08 */ NNSG3dResDictTreeNode mNode[1];
} NNSG3dResDict;

// Header of a data block of a resource file.
typedef struct NNSG3dResDataBlockHeader {
    /* 00 */ u32 mSignature;
    /* 04 */ u32 mSize;
} NNSG3dResDataBlockHeader;

typedef struct NNSG3dResTex NNSG3dResTex;

typedef u32 NNSG3dTexKey;

typedef u32 NNSG3dPlttKey;

typedef struct NNSG3dResTexInfo {
    /* 00 */ NNSG3dTexKey mVramKey;
    /* 04 */ u16 mSizeTex;
    /* 06 */ u16 mOfsDict;
    /* 08 */ u16 mFlag;
    /* 0a */ u16 mDummy_;
    /* 0c */ u32 mOfsTex;
} NNSG3dResTexInfo;

typedef struct NNSG3dResTex4x4Info {
    /* 00 */ NNSG3dTexKey mVramKey;
    /* 04 */ u16 mSizeTex;
    /* 06 */ u16 mOfsDict;
    /* 08 */ u16 mFlag;
    /* 0a */ u16 mDummy_;
    /* 0c */ u32 mOfsTex;
    /* 10 */ u32 mOfsTexPlttIdx;
} NNSG3dResTex4x4Info;

typedef struct NNSG3dResPlttInfo {
    /* 00 */ NNSG3dPlttKey mVramKey;
    /* 04 */ u16 mSizePltt;
    /* 06 */ u16 mFlag;
    /* 08 */ u16 mOfsDict;
    /* 0a */ u16 mDummy_;
    /* 0c */ u32 mOfsPlttData;
} NNSG3dResPlttInfo;

struct NNSG3dResTex {
    /* 00 */ NNSG3dResDataBlockHeader mHeader;
    /* 08 */ NNSG3dResTexInfo mTexInfo;
    /* 18 */ NNSG3dResTex4x4Info mTex4x4Info;
    /* 2c */ NNSG3dResPlttInfo mPlttInfo;
    /* 3c */ NNSG3dResDict mDict;
};

void NNS_G3dPlttSetPlttKey(NNSG3dResTex *pTex, NNSG3dPlttKey plttKey);
u32 NNS_G3dPlttGetRequiredSize(const NNSG3dResTex *pTex);

#ifdef __cplusplus
}
#endif
