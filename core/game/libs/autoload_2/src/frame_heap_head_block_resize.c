#include "frame_heap_head_block_resize.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "heap_frame_allocator.h"


u32 ResizeFrameHeapHeadBlock(NNSFndHeapHandle a, void *b, u32 c) {
    NNSiFndFrmHeapHead *d;
    u8 *e;
    u8 *f;
    u32 g;

    d = FRM_HEAP_BODY(a);
    if (c == 0) {
        c = 1;
    }
    c = (c + 3) & ~3;
    f = d->mHeadAllocator;
    e = (u8 *) (c + (u32) b);
    g = f - (u8 *) b;  // PORT: cast
    if (c == g) {
        return c;
    }
    if (c > g) {
        if (e - d->mTailAllocator > 0) {
            return 0;
        }
        if ((u16) (a->mAttribute & 0xff) & 1) {
            MIi_CpuClear32(0, f, c - g);
        }
    }
    d->mHeadAllocator = e;
    return c;
}
