#include "autoload_3/halt_thread_state.h"
#include "heap_block_free_and_resize.h"

u8 gThreadCreated;
u8 gHaltLatch;
Heap *gThreadStackHeap;
void *gThreadStackBlock;
OSThread gThread;
