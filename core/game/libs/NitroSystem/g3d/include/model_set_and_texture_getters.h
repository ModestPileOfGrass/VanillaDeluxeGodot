#pragma once

#include "types.h"
#include "render_object_resources_2.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TEXTURE_FILE_TAG_WORD 0x30585442

typedef struct NNSG3dResFileHeader {
    /* 00 */ u32 mSigVal;
    /* 04 */ u16 mByteOrder;
    /* 06 */ u16 mVersion;
    /* 08 */ u32 mFileSize;
    /* 0c */ u16 mHeaderSize;
    /* 0e */ u16 mDataBlocks;
} NNSG3dResFileHeader;

typedef struct NNSG3dResMdlSet NNSG3dResMdlSet;

typedef struct NNSG3dResMdlSet {
    /* 00 */ NNSG3dResDataBlockHeader mHeader;
    /* 08 */ NNSG3dResDict mDict;
} NNSG3dResMdlSet;

NNSG3dResTex *NNS_G3dGetTex(NNSG3dResFileHeader *file);
NNSG3dResMdlSet *NNS_G3dGetMdlSet(const NNSG3dResFileHeader *header);

#ifdef __cplusplus
}
#endif
