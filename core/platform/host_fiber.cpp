// Stacks for the game's threads. A switch only exchanges the stack pointer, so the complete state of every thread is on
// its own stack and can be copied away and back (state.cpp). Windows fibers keep it in a hidden place instead.
#ifdef _WIN32  // other targets: see host_fiber_wasm.cpp
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "platform.h"
#include "host_fiber.h"

enum { STACK_SIZE = 1 << 20, MAX_FIBERS = 72 };

struct HostFiber {
    uint32_t used;
    uint32_t sp;            // while it does not run
    uint32_t depth;         // deepest use seen at a save, for reports
    void (*entry)(void *);
    void *arg;
    uint8_t *stack;         // lowest address. Kept for the next user of this place, so addresses never change
};

static HostFiber sFibers[MAX_FIBERS];
static HostFiber *sCurrent;  // NULL = the host
static uint32_t sHostSp, sHostTib[4];

// The thread information block says where the stack ends. Windows looks at it when an exception happens.
enum { TIB_HANDLERS = 0x00, TIB_BASE = 0x04, TIB_LIMIT = 0x08, TIB_MEMORY = 0xe0c };
#define TIB(offset) (*(volatile uint32_t __attribute__((address_space(257))) *) (offset))  // 257 = relative to FS
static void tib_get(uint32_t t[4]) {
    t[0] = TIB(TIB_HANDLERS);
    t[1] = TIB(TIB_BASE);
    t[2] = TIB(TIB_LIMIT);
    t[3] = TIB(TIB_MEMORY);
}
static void tib_set(const uint32_t t[4]) {
    TIB(TIB_HANDLERS) = t[0];
    TIB(TIB_BASE) = t[1];
    TIB(TIB_LIMIT) = t[2];
    TIB(TIB_MEMORY) = t[3];
}

// Saves what a called function must keep, stores the stack pointer in *from and goes on with the stack `to`.
__declspec(naked) static void __cdecl switch_stack(uint32_t *from, uint32_t to) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        push ebp
        push ebx
        push esi
        push edi
        sub esp, 8
        stmxcsr [esp]
        fnstcw [esp + 4]
        mov [eax], esp
        mov esp, ecx
        ldmxcsr [esp]
        fldcw [esp + 4]
        add esp, 8
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

static void __cdecl fiber_main(void) {
    HostFiber *f = sCurrent;
    f->entry(f->arg);
    hw_panic("a game thread returned");
}

extern "C" void host_fibers_begin(void) {}
extern "C" void host_fibers_end(void) {
    for (HostFiber &f : sFibers) {
        if (f.stack) VirtualFree(f.stack, 0, MEM_RELEASE);
        memset(&f, 0, sizeof f);
    }
    sCurrent = nullptr;
}

// A fixed place if it is free, so that two runs (or two PCs) with the same input are equal down to the last pointer.
static bool make_stack(HostFiber *f) {
    const UINT_PTR place = 0x30000000 + (UINT_PTR) (f - sFibers) * 0x110000;
    f->stack = (uint8_t *) VirtualAlloc((void *) place, STACK_SIZE + 0x1000, MEM_RESERVE, PAGE_NOACCESS);
    if (!f->stack) f->stack = (uint8_t *) VirtualAlloc(nullptr, STACK_SIZE + 0x1000, MEM_RESERVE, PAGE_NOACCESS);
    return f->stack && VirtualAlloc(f->stack + 0x1000, STACK_SIZE, MEM_COMMIT, PAGE_READWRITE);
}

extern "C" HostFiber *host_fiber_create(void (*entry)(void *), void *arg) {
    HostFiber *f = nullptr;
    for (HostFiber &x : sFibers)
        if (!x.used) {
            f = &x;
            break;
        }
    if (!f) hw_panic("too many game threads");
    // The game's code has no stack probes, so the whole stack is committed at once. The page below it stays out of reach.
    if (!f->stack && !make_stack(f)) hw_panic("no memory for a game stack");
    f->used = 1;
    f->depth = 0;
    f->entry = entry;
    f->arg = arg;
    uint32_t *sp = (uint32_t *) (f->stack + 0x1000 + STACK_SIZE - 64);
    *--sp = 0;                            // fiber_main has no caller
    *--sp = (uint32_t) (UINT_PTR) fiber_main;
    for (int i = 0; i < 4; i++) *--sp = 0;  // ebp ebx esi edi
    uint32_t mxcsr;
    uint16_t cw;
    __asm {
        stmxcsr mxcsr
        fnstcw cw
    }
    *--sp = cw;
    *--sp = mxcsr;
    f->sp = (uint32_t) (UINT_PTR) sp;
    return f;
}

extern "C" void host_fiber_delete(HostFiber *f) {
    if (f && f != sCurrent) f->used = 0;
}

extern "C" void host_fiber_switch(HostFiber *f) {
    if (f == sCurrent) return;
    HostFiber *from = sCurrent;
    uint32_t t[4] = {0xffffffff, 0, 0, 0};
    if (!from) tib_get(sHostTib);
    if (f) {
        t[1] = (uint32_t) (UINT_PTR) f->stack + 0x1000 + STACK_SIZE;
        t[2] = (uint32_t) (UINT_PTR) f->stack + 0x1000;
        t[3] = (uint32_t) (UINT_PTR) f->stack;
    } else {
        memcpy(t, sHostTib, sizeof t);
    }
    sCurrent = f;
    tib_set(t);
    switch_stack(from ? &from->sp : &sHostSp, f ? f->sp : sHostSp);
}

extern "C" HostFiber *host_fiber_current(void) { return sCurrent; }

// ---------------------------------------------------------------- copies, see host_fiber.h
struct Entry { uint32_t slot, sp, size, entry, arg; };

extern "C" size_t host_fibers_size(void) {
    size_t n = 4;
    for (HostFiber &f : sFibers)
        if (f.used) n += sizeof(Entry) + ((uint32_t) (UINT_PTR) f.stack + 0x1000 + STACK_SIZE - f.sp);
    return n;
}

extern "C" size_t host_fibers_save(void *out) {
    if (sCurrent) hw_panic("the game cannot be saved from its own thread");
    uint8_t *p = (uint8_t *) out + 4;
    uint32_t count = 0;
    for (HostFiber &f : sFibers) {
        if (!f.used) continue;
        const uint32_t top = (uint32_t) (UINT_PTR) f.stack + 0x1000 + STACK_SIZE;
        Entry e = {(uint32_t) (&f - sFibers), f.sp, top - f.sp, (uint32_t) (UINT_PTR) f.entry, (uint32_t) (UINT_PTR) f.arg};
        if (e.size > f.depth) f.depth = e.size;
        memcpy(p, &e, sizeof e);
        memcpy(p + sizeof e, (void *) (UINT_PTR) f.sp, e.size);
        p += sizeof e + e.size;
        count++;
    }
    memcpy(out, &count, 4);
    return (size_t) (p - (uint8_t *) out);
}

extern "C" void host_fibers_load(const void *in) {
    if (sCurrent) hw_panic("the game cannot be loaded from its own thread");
    uint32_t count;
    memcpy(&count, in, 4);
    const uint8_t *p = (const uint8_t *) in + 4;
    for (HostFiber &f : sFibers) f.used = 0;
    while (count--) {
        Entry e;
        memcpy(&e, p, sizeof e);
        HostFiber &f = sFibers[e.slot];
        f.used = 1;
        f.sp = e.sp;
        f.entry = (void (*)(void *)) (UINT_PTR) e.entry;
        f.arg = (void *) (UINT_PTR) e.arg;
        memcpy((void *) (UINT_PTR) e.sp, p + sizeof e, e.size);
        p += sizeof e + e.size;
    }
}

// For a state from another PC: is every stack at the same place here?
extern "C" int host_fibers_fit(const void *in) {
    uint32_t count;
    memcpy(&count, in, 4);
    const uint8_t *p = (const uint8_t *) in + 4;
    while (count--) {
        Entry e;
        memcpy(&e, p, sizeof e);
        if (e.slot >= MAX_FIBERS) return 0;
        HostFiber &f = sFibers[e.slot];
        if (!f.stack && !make_stack(&f)) return 0;
        if (e.sp + e.size != (uint32_t) (UINT_PTR) f.stack + 0x1000 + STACK_SIZE) return 0;
        p += sizeof e + e.size;
    }
    return 1;
}

extern "C" int host_fibers_compare(const void *copy, int *leftovers, int change) {
    uint32_t count, used = 0;
    memcpy(&count, copy, 4);
    const uint8_t *p = (const uint8_t *) copy + 4;
    for (HostFiber &f : sFibers) used += f.used;
    int other = used != count;
    *leftovers = 0;
    while (count--) {
        Entry e;
        memcpy(&e, p, sizeof e);
        const HostFiber &f = sFibers[e.slot];
        if (!f.used || f.sp != e.sp || (uint32_t) (UINT_PTR) f.entry != e.entry || (uint32_t) (UINT_PTR) f.arg != e.arg) {
            other = 1;
        } else {
            uint8_t *now = (uint8_t *) (UINT_PTR) e.sp;
            for (uint32_t i = 0; i < e.size; i++) {
                if (now[i] == p[sizeof e + i]) continue;
                ++*leftovers;
                if (change) now[i] = p[sizeof e + i];
            }
        }
        p += sizeof e + e.size;
    }
    return other;
}

extern "C" uint32_t host_fibers_sum(void) {
    uint32_t h = 1;
    for (const HostFiber &f : sFibers)
        if (f.used) h = (h ^ f.sp ^ (uint32_t) (&f - sFibers)) * 0x9e3779b1;
    return h;
}

extern "C" void host_fibers_poison(uint32_t seed) {
    for (HostFiber &f : sFibers) {
        if (!f.used) continue;
        uint32_t *p = (uint32_t *) (UINT_PTR) f.sp;
        const uint32_t *low = (const uint32_t *) (UINT_PTR) (f.stack + 0x1000);
        for (int i = 0; i < 0x4000 && p > low; i++) {
            seed = seed * 1664525 + 1013904223;
            *--p = seed;
        }
    }
}
#endif
