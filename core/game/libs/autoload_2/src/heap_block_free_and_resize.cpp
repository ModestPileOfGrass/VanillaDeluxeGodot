#include "heap_block_free_and_resize.h"
#include "thread_scheduler_2.h"
#include "thread_sync_and_console_info_7.h"
#include "arena_cache_init_2.h"
#include "fixed_vector_math_4.h"
#include "thread_sync_and_console_info_8.h"
#include "heap_expanded_allocator.h"
#include "parent_start_and_heap_forwarding.h"
#include "heap_list_common_head.h"
#include "dma_copy_fill_wait_5.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "frame_heap_head_block_resize.h"
#include "heap_frame_allocator.h"
#include "main/zero_vector.h"
#include "types.h"

extern "C" {

#include "autoload_3/main_heap_settings.h"
#include "autoload_3/thread_and_vram_state.h"
#include "main/halt_screen_and_irq_wait.h"
}

u16 gHeapOptionFlags __attribute__((aligned(4))) = 3;
void *gExpHeapSlotTable[22] = {0,
                               0,
                               DestructExpHeapObject,
                               DeleteExpHeapObject,
                               LockExpHeapMutex,
                               UnlockExpHeapMutex,
                               TryLockExpHeapMutex,
                               DestroyExpHeapHandle,
                               AllocExpHeapBlock,
                               FreeExpHeapBlock,
                               FreeAllExpHeapBlocks,
                               NopAlwaysOneExpHeapSlotNine,
                               NopExpHeapSlotTen,
                               ResizeExpHeapBlock,
                               GetExpHeapBlockSize,
                               GetExpHeapWordAlignedSize,
                               GetExpHeapSizeFourByteAlign,
                               GetExpHeapAllocatableSize,
                               GetExpHeapTotalFreeSize,
                               SetExpHeapGroupId,
                               GetExpHeapGroupId,
                               NopAlwaysZeroExpHeapShrink};
void *gFrameHeapSlotTable[22] = {0,
                                 0,
                                 DestructFrameHeapObject,
                                 DeleteFrameHeapObject,
                                 NopHeapLock,
                                 NopHeapUnlock,
                                 NopAlwaysOneHeapTryLock,
                                 DestroyFrameHeapHandle,
                                 AllocFrameHeapBlock,
                                 HaltOnFrameHeapFreeBlock,
                                 FreeAllFrameHeapBlocks,
                                 NopAlwaysOneFrameHeapSlotNine,
                                 NopFrameHeapSlotTen,
                                 ResizeFrameHeapBlock,
                                 NopAlwaysMinusOneFrameBlockSize,
                                 GetFrameHeapWordAlignedSize,
                                 GetFrameHeapSizeFourByteAlign,
                                 GetFrameHeapAllocatableSize,
                                 GetFrameHeapAllocatableSizeAlign4,
                                 NopAlwaysZeroFrameHeapSetGroup,
                                 NopAlwaysZeroFrameHeapGetGroup,
                                 ShrinkFrameHeapToUsed};
void *gDefaultHeapSlotTable[22] = {0,
                                   0,
                                   DestructDefaultHeapObject,
                                   DeleteDefaultHeapObject,
                                   NopHeapLock,
                                   NopHeapUnlock,
                                   NopAlwaysOneHeapTryLock,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0};

void SwapCurrentHeapOnThreadSwitch(void *stoppingThread, void *startingThread) {
    OS_SetThreadParameter((OSThread *) stoppingThread, (u32) gCurrentHeap);
    gCurrentHeap = (Heap *) OS_GetThreadParameter((OSThread *) startingThread);
    OS_SetThreadParameter((OSThread *) startingThread, 0);
    if (gPreviousSwitchCallback != NULL) {
        gPreviousSwitchCallback(stoppingThread, startingThread);
    }
}

void SetThreadHeap(void *thread, void *heap) {
    if (thread == OSi_ThreadInfo.mUnk_04) {
        SetCurrentHeap((Heap *) heap);
    } else {
        OS_SetThreadParameter((OSThread *) thread, (u32) heap);
    }
}

void HookThreadSwitch(void) {
    u32 i;

    i = OS_DisableInterrupts();
    gPreviousSwitchCallback =
        (void (*)(void *, void *)) OS_SetSwitchThreadCallback((void *) SwapCurrentHeapOnThreadSwitch);
    OS_RestoreInterrupts(i);
}

void *CreateMainHeapInBlock(void *block, s32 size) {
    Heap *heap;

    heap = CreateExpHeapInBlock(block, size);
    if (heap != NULL) {
        gMainHeap = heap;
        gCurrentHeap = heap;
    }
    gUnreadSetByCreateMainHeapInBlock = 1;
    return heap;
}

void CreateMainHeapAndHookThreadSwitch(void) {
    s32 s;
    void *r;
    gMainHeapArena = (OSArenaId) 0;
    s = *((volatile s32 *) (&gMainHeapSizeOverride));
    if (gMainHeapSizeOverride == 0) {
        r = OS_GetArenaLo((OSArenaId) 0);
        s = (s32) OS_GetArenaHi(gMainHeapArena) - ((s32) r + 31 & ~31);
    }
    if (CreateMainHeapInBlock(OS_AllocFromArenaLo(gMainHeapArena, s, 32), s) != 0) {
        HookThreadSwitch();
    }
}

void InitHeapFields(Heap *self, void *start, void *extent, Heap *parent) {
    *(void **) self = &gDefaultHeapSlotTable[2];
    self->mStart = (u32) start;
    self->mExtent = (u32) extent;
    self->mParent = parent;
    self->mBits = 0;
    self->mBits = HEAP_FLAG_HALT_ON_ZERO_RESULT;
}

Heap *InitExpHeapWithMutex(Heap *self, void *a, s32 b, Heap *c, NNSFndHeapHandle d) {
    InitHeapFields(self, a, (void *) b, c);
    *(void **) self = &gExpHeapSlotTable[2];
    self->mHandle = d;
    OS_InitMutex(&self->mMutex);
    return self;
}

Heap *InitFrameHeapWithoutMutex(Heap *self, void *start, s32 extent, Heap *parent, NNSFndHeapHandle handle) {
    InitHeapFields(self, start, (void *) extent, parent);
    *(void **) self = &gFrameHeapSlotTable[2];
    self->mHandle = handle;
    return self;
}

void DestructDefaultHeapObject(Heap *self) {
    *(void **) self = &gDefaultHeapSlotTable[2];
}

Heap *DeleteDefaultHeapObject(Heap *self) {
    *(void **) self = &gDefaultHeapSlotTable[2];
    operator delete(self);
    return self;
}

void SetDefaultHeapSlotTable(Heap *self) {
    *(void **) self = &gDefaultHeapSlotTable[2];
}

Heap *DestructExpHeapObject(Heap *self) {
    *(void **) self = &gExpHeapSlotTable[2];
    SetDefaultHeapSlotTable(self);
    return self;
}

Heap *DeleteExpHeapObject(Heap *self) {
    *(void **) self = &gExpHeapSlotTable[2];
    SetDefaultHeapSlotTable(self);
    operator delete(self);
    return self;
}

Heap *DestructFrameHeapObject(Heap *self) {
    *(void **) self = &gFrameHeapSlotTable[2];
    SetDefaultHeapSlotTable(self);
    return self;
}

Heap *DeleteFrameHeapObject(Heap *self) {
    *(void **) self = &gFrameHeapSlotTable[2];
    SetDefaultHeapSlotTable(self);
    operator delete(self);
    return self;
}

Heap *CreateExpHeapInBlock(void *block, s32 size) {
    s32 innerSize;
    void *innerStart;
    NNSFndHeapHandle handle;

    innerSize = size - 0x30;
    innerStart = (Heap *) block + 1;
    handle = NNS_FndCreateExpHeapEx(innerStart, innerSize, gHeapOptionFlags);
    if (handle != NULL) {
        if (block != NULL) {
            InitExpHeapWithMutex((Heap *) block, innerStart, innerSize, NULL, handle);
        }
        return (Heap *) block;
    }
    return NULL;
}

Heap *CreateExpHeap(s32 a, Heap *b) {
    Heap *h;
    u32 t;
    s32 n;
    Heap *p;
    void *q;
    NNSFndHeapHandle e;

    h = b;
    if (h == NULL) {
        h = gCurrentHeap;
    }
    if (a == -1) {
        t = GetHeapAllocatableSize(h, 4);
        if (t < 0x7c) {
            return NULL;
        }
        n = t - 0x30;
    } else {
        n = ((a + 3) & ~3) + 0x4c;
        t = n + 0x30;
    }
    p = (Heap *) AllocFromHeapEx(h, t, 4);
    if (p != NULL) {
        q = p + 1;
        e = NNS_FndCreateExpHeapEx(q, n, gHeapOptionFlags);
        if (e == NULL) {
            FreeToHeap(h, p);
            p = NULL;
        } else if (p != NULL) {
            InitExpHeapWithMutex(p, q, n, h, e);
        }
    }
    return p;
}

Heap *CreateFrameHeapEx(s32 a, Heap *b, s32 c) {
    Heap *h;
    s32 d;
    u32 t;
    Heap *p;
    u32 n;
    void *q;
    NNSFndHeapHandle e;
    h = b;
    if (h == 0) {
        h = gCurrentHeap;
    }
    if (c < 0) {
        c = -c;
    }
    if (c < 4) {
        c = 4;
    }
    n = ~(c - 1) & c + 0x47;
    if (a == -1) {
        t = GetHeapAllocatableSize(h, c);
        if (t < n) {
            return 0;
        }
        d = t - n + 0x30;
    } else {
        t = n + a;
        d = a + 0x30;
    }
    p = (Heap *) AllocFromHeapEx(h, t, c);
    if (p != 0) {
        q = (u8 *) p + n - 0x30;
        e = NNS_FndCreateFrmHeapEx(q, d, gHeapOptionFlags);
        if (e == 0) {
            FreeToHeap(h, p);
            p = 0;
        } else if (p != 0) {
            InitFrameHeapWithoutMutex(p, q, d, h, e);
        }
    }
    return p;
}

Heap *CreateFrameHeap(s32 a, Heap *b) {
    return CreateFrameHeapEx(a, b, 4);
}

void LockHeap(Heap *self) {
    if (OS_GetProcMode() != 31 && !(self->mBits & HEAP_FLAG_LOCK_ANY_PROC_MODE)) {
        HaltWithRegisters();
    }
    self->Lock();
}

void UnlockHeap(Heap *self) {
    self->Unlock();
}

void NopHeapLock(void) {}

void NopHeapUnlock(void) {}

s32 NopAlwaysOneHeapTryLock(void) {
    return 1;
}

void LockExpHeapMutex(Heap *self) {
    OS_LockMutex(&self->mMutex);
}

void UnlockExpHeapMutex(Heap *self) {
    OS_UnlockMutex(&self->mMutex);
}

void TryLockExpHeapMutex(Heap *self) {
    OS_TryLockMutex(&self->mMutex);
}

void DeleteHeap(Heap *self) {
    Heap *p;

    LockHeap(self);
    self->DestroyLibraryHeap();
    self->mStart = NULL;
    self->mExtent = NULL;
    UnlockHeap(self);
    p = self->mParent;
    self->func_v0();
    if (p != NULL) {
        FreeToHeap(p, self);
    }
}

void DeleteHeapWrapper(Heap *self) {
    DeleteHeap(self);
}

void DestroyExpHeapHandle(Heap *self) {
    NNS_FndDestroyExpHeap(self->mHandle);
    self->mHandle = NULL;
}

void DestroyFrameHeapHandle(Heap *self) {
    NNS_FndDestroyFrmHeap(self->mHandle);
    self->mHandle = NULL;
}

void *AllocFromHeapEx(Heap *self, u32 a, s32 b) {
    void *r;

    LockHeap(self);
    if (a == -1) {
        a = GetHeapAllocatableSize(self, b);
    }
    r = self->AllocBlock(a, b);
    if (gAllocHook != NULL && (self->mBits & HEAP_FLAG_ALLOC_HOOK)) {
        gAllocHook(self, r, a, b);
    }
    if (r == NULL && (self->mBits & HEAP_FLAG_HALT_ON_ZERO_RESULT)) {
        HaltWithRegisters();
    }
    UnlockHeap(self);
    return r;
}

s32 ComputeRoundedAlignment(s32 alignment, u32 minimumAlignment) {
    s32 sign;
    u32 magnitude;

    if (alignment >= 0) {
        sign = 1;
    } else {
        sign = -1;
    }
    magnitude = alignment * sign;
    while (minimumAlignment < magnitude) {
        minimumAlignment <<= 1;
    }
    return minimumAlignment * sign;
}

void AllocExpHeapBlock(Heap *self, void *a, s32 b) {
    NNS_FndAllocFromExpHeapEx(self->mHandle, (u32) a, ComputeRoundedAlignment(b, 4));
}

void AllocFrameHeapBlock(Heap *self, void *a, s32 b) {
    NNS_FndAllocFromFrmHeapEx(self->mHandle, (u32) a, ComputeRoundedAlignment(b, 4));
}

s32 NopAlwaysOneExpHeapSlotNine(void) {
    return 1;
}

s32 NopAlwaysOneFrameHeapSlotNine(void) {
    return 1;
}

void CallHeapSlotTenLocked(Heap *self) {
    LockHeap(self);
    self->func_v10();
    UnlockHeap(self);
}

void NopExpHeapSlotTen(void) {}

void NopFrameHeapSlotTen(void) {}

u32 GetHeapAllocatableSizeWordAligned(Heap *self) {
    u32 r;

    LockHeap(self);
    r = self->GetAllocatableSizeWordAligned();
    UnlockHeap(self);
    return r;
}

u32 GetExpHeapWordAlignedSize(Heap *self) {
    return NNS_FndGetAllocatableSizeForExpHeapEx(self->mHandle, 4);
}

u32 GetFrameHeapWordAlignedSize(Heap *self) {
    return NNS_FndGetAllocatableSizeForFrmHeapEx(self->mHandle, 4);
}

u32 GetExpHeapSizeFourByteAlign(Heap *self) {
    return NNS_FndGetAllocatableSizeForExpHeapEx(self->mHandle, 4);
}

u32 GetFrameHeapSizeFourByteAlign(Heap *self) {
    return NNS_FndGetAllocatableSizeForFrmHeapEx(self->mHandle, 4);
}

u32 GetHeapAllocatableSize(Heap *self, s32 alignment) {
    u32 size;

    LockHeap(self);
    size = self->GetAllocatableSize(alignment);
    UnlockHeap(self);
    return size;
}

u32 GetExpHeapAllocatableSize(Heap *self, s32 a) {
    return NNS_FndGetAllocatableSizeForExpHeapEx(self->mHandle, a);
}

u32 GetFrameHeapAllocatableSize(Heap *self, s32 a) {
    return NNS_FndGetAllocatableSizeForFrmHeapEx(self->mHandle, a);
}

u32 GetExpHeapTotalFreeSize(Heap *self) {
    return NNS_FndGetTotalFreeSizeForExpHeap(self->mHandle);
}

u32 GetFrameHeapAllocatableSizeAlign4(Heap *self) {
    return NNS_FndGetAllocatableSizeForFrmHeapEx(self->mHandle, 4);
}

u32 ResizeHeapBlock(Heap *self, s32 block, s32 size) {
    u32 r;

    LockHeap(self);
    r = self->ResizeBlock(block, size);
    UnlockHeap(self);
    return r;
}

u32 ResizeExpHeapBlock(Heap *self, void *a, u32 b) {
    return NNS_FndResizeForMBlockExpHeap(self->mHandle, a, b);
}

u32 ResizeFrameHeapBlock(Heap *self, void *a, u32 b) {
    return ResizeFrameHeapHeadBlock(self->mHandle, a, b);
}

void FreeToHeap(Heap *self, void *a) {
    if (a == NULL) {
        return;
    }
    LockHeap(self);
    if (gFreeHook != NULL && (self->mBits & HEAP_FLAG_FREE_HOOK)) {
        gFreeHook(self, a);
    }
    self->FreeBlock(a);
    UnlockHeap(self);
}

void FreeExpHeapBlock(Heap *self, void *a) {
    if (a != NULL) {
        NNS_FndFreeToExpHeap(self->mHandle, a);
    }
}

void HaltOnFrameHeapFreeBlock(Heap *self, void *a) {
    if (a != NULL) {
        HaltWithRegisters();
    }
}

void FreeVisitedBlock(void *block, NNSFndHeapHandle handle) {
    NNS_FndFreeToExpHeap(handle, block);
}

void FreeAllExpHeapBlocks(Heap *self) {
    NNS_FndVisitAllocatedForExpHeap(self->mHandle, (void (*)(void *, NNSFndHeapHandle, u32)) FreeVisitedBlock, 0);
}

void FreeAllFrameHeapBlocks(Heap *self) {
    NNS_FndFreeToFrmHeap(self->mHandle, 3);
}

u32 GetHeapBlockSize(Heap *self, void *block) {
    u32 size;

    LockHeap(self);
    size = self->GetBlockSize(block);
    UnlockHeap(self);
    return size;
}

u8 gUnreadSetByCreateMainHeapInBlock;
void (*gFreeHook)(Heap *a, void *b);
Heap *gCurrentHeap;
Heap *gMainHeap;
void (*gPreviousSwitchCallback)(void *a, void *b);
OSArenaId gMainHeapArena;
Heap *gProcessHeap;
void (*gAllocHook)(Heap *a, void *b, u32 c, s32 d);
s32 gMainHeapSizeOverride;

inline ZeroVector::ZeroVector() {
    mX = 0;
    mY = 0;
    mZ = 0;
}

ZeroVector gZeroVector;
