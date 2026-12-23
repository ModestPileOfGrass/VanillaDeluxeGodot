#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSiFndArchiveHeader {
    /* 00 */ u32 mSignature;
    /* 04 */ u16 mByteOrder;
    /* 06 */ u16 mVersion;
    /* 08 */ u8 mFileSize[4];
    /* 0c */ u16 mHeaderSize;
    /* 0e */ u16 mDataBlocks;
} NNSiFndArchiveHeader;

// Values of NNSiFndArchiveHeader.mSignature, mByteOrder and mVersion that ArchiveHeaderMatches accepts, and the kind
// words of the three blocks (the ASCII tags "NARC", "BTAF", "BTNF" and "GMIF" as words).
#define ARCHIVE_HEADER_SIGNATURE 0x4352414e

#define ARCHIVE_HEADER_BYTE_ORDER 0xfffe

#define ARCHIVE_HEADER_VERSION 0x100

u32 ArchiveHeaderMatches(NNSiFndArchiveHeader *header);

#ifdef __cplusplus
}
#endif
