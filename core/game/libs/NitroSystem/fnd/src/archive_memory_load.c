#include "archive_memory_load.h"

u32 ArchiveHeaderMatches(NNSiFndArchiveHeader *header) {
    if (header->mSignature != ARCHIVE_HEADER_SIGNATURE) {
        return 0;
    }
    if (header->mByteOrder != ARCHIVE_HEADER_BYTE_ORDER) {
        return 0;
    }
    return header->mVersion == ARCHIVE_HEADER_VERSION ? 1 : 0;
}
