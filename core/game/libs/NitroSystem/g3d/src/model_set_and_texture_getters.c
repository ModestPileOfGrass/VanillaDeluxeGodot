#include "model_set_and_texture_getters.h"
#include "linked_list_ops.h"

NNSG3dResMdlSet *NNS_G3dGetMdlSet(const NNSG3dResFileHeader *header) {
    u32 *blockOffsets;

    blockOffsets = PTR_AT(u32, header, header->mHeaderSize);
    return PTR_AT(NNSG3dResMdlSet, header, blockOffsets[0]);
}

// Returns the texture block of a model or texture file, or NULL when the file has none.
NNSG3dResTex *NNS_G3dGetTex(NNSG3dResFileHeader *file) {
    u32 *blocks;

    blocks = PTR_AT(u32, file, file->mHeaderSize);
    if (file->mDataBlocks == 1) {
        if (file->mSigVal == TEXTURE_FILE_TAG_WORD) {
            return PTR_AT(NNSG3dResTex, file, blocks[0]);
        }
        return 0;
    }
    return PTR_AT(NNSG3dResTex, file, blocks[1]);
}
