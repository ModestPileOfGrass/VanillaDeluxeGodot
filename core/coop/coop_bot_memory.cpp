// For tests only: how much of the game's memory is free.
#include "types.h"
#include "main/file_slot.h"
#include "heap_block_free_and_resize.h"
#include "heap_expanded_allocator.h"

// Free bytes of the game's two heaps, and their largest free pieces: main, main piece, objects, objects piece
extern "C" void coop_bot_memory_free(u32 out[4]) {
    Heap *const heaps[2] = {gMainHeap, gProcessHeap};
    for (s32 i = 0; i < 2; i++) {
        out[i * 2] = out[i * 2 + 1] = 0;
        if (heaps[i] == NULL || heaps[i]->mHandle == NULL) continue;
        NNSiFndExpHeapHead *body = EXP_HEAP_BODY((NNSiFndHeapHead *) heaps[i]->mHandle);
        for (NNSiFndExpHeapMBlockHead *b = body->mMbFreeList.mHead; b != NULL; b = b->mMBHeadNext) {
            out[i * 2] += b->mBlockSize;
            if (b->mBlockSize > out[i * 2 + 1]) out[i * 2 + 1] = b->mBlockSize;
        }
    }
}
