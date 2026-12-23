#pragma once

#include "types.h"
#include "heap_expanded_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 ResizeFrameHeapHeadBlock(NNSFndHeapHandle a, void *b, u32 c);

#ifdef __cplusplus
}
#endif
