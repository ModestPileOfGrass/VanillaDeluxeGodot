// Game threads for WebAssembly, on Binaryen's Asyncify (run `wasm-opt --asyncify` on the linked module).
// A switch unwinds the running thread into its buffer and rewinds the other one. Both its C stack and that buffer are in
// linear memory, so a thread can be copied away and back. Only host_run may sit below a switch: call it from outside
// for anything that can switch (hw_step for example).
#ifdef __wasm__
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "platform.h"
#include "host_fiber.h"

#define ASYNCIFY(name) extern "C" __attribute__((import_module("asyncify"), import_name(#name))) void asyncify_##name
ASYNCIFY(start_unwind)(void *);
ASYNCIFY(stop_unwind)(void);
ASYNCIFY(start_rewind)(void *);
ASYNCIFY(stop_rewind)(void);

enum { STACK_SIZE = 1 << 18, BUFFER_SIZE = 1 << 16, MAX_FIBERS = 72 };
struct Buffer { uint8_t *at, *end; uint8_t data[BUFFER_SIZE]; };  // the first two words are Asyncify's
struct HostFiber {
    uint32_t used, sp, started;
    void (*entry)(void *);
    void *arg;
    Buffer buf;
};

static HostFiber sFibers[MAX_FIBERS], sHost;
alignas(16) static uint8_t sStacks[MAX_FIBERS][STACK_SIZE];
static HostFiber *sCurrent, *sNext;  // NULL = the host
static int sSwitching, sRewinding;

__attribute__((noinline)) static uint32_t get_sp(void) {
    uint32_t v;
    __asm__(".globaltype __stack_pointer, i32\n global.get __stack_pointer\n local.set %0" : "=r"(v));
    return v;
}
__attribute__((noinline)) static void set_sp(uint32_t v) {
    __asm__(".globaltype __stack_pointer, i32\n local.get %0\n global.set __stack_pointer" ::"r"(v));
}
static uint32_t top_of(const HostFiber *f) { return (uint32_t) sStacks[f - sFibers] + STACK_SIZE; }
static uint32_t used_of(const HostFiber &f) { return (uint32_t) (f.buf.at - f.buf.data); }

// No locals of its own may live on the C stack here: the stack pointer changes under its feet.
static uint32_t sHostTop;
extern "C" __attribute__((export_name("host_run"), noinline)) void host_run(void (*fn)(void *), void *arg) {
    sHost.entry = fn, sHost.arg = arg, sHost.started = 0;
    sCurrent = nullptr;
    sHostTop = get_sp();
    for (;;) {
        static HostFiber *f;
        f = sCurrent ? sCurrent : &sHost;
        set_sp(f->started ? f->sp : sCurrent ? top_of(f) : sHostTop);
        if (f->started) {
            sRewinding = 1;
            asyncify_start_rewind(&f->buf);
        }
        f->started = 1;
        f->entry(f->arg);
        if (!sSwitching) {
            if (sCurrent) hw_panic("a game thread returned");
            set_sp(sHostTop);
            return;
        }
        sSwitching = 0;
        asyncify_stop_unwind();
        sCurrent = sNext;
    }
}

extern "C" void host_fiber_switch(HostFiber *to) {
    if (sRewinding) {  // back again
        asyncify_stop_rewind();
        sRewinding = 0;
        return;
    }
    if (to == sCurrent) return;
    HostFiber *f = sCurrent ? sCurrent : &sHost;
    f->sp = get_sp();
    f->buf.at = f->buf.data;
    f->buf.end = f->buf.data + BUFFER_SIZE;  // Asyncify traps if a thread needs more
    sNext = to;
    sSwitching = 1;
    asyncify_start_unwind(&f->buf);
}

extern "C" HostFiber *host_fiber_current(void) { return sCurrent; }
extern "C" void host_fibers_begin(void) {}
extern "C" void host_fibers_end(void) {
    memset(sFibers, 0, sizeof sFibers);
    sCurrent = nullptr;
}
extern "C" HostFiber *host_fiber_create(void (*entry)(void *), void *arg) {
    for (HostFiber &f : sFibers)
        if (!f.used) {
            f.used = 1, f.started = 0, f.sp = top_of(&f), f.entry = entry, f.arg = arg;
            f.buf.at = f.buf.data;
            return &f;
        }
    hw_panic("too many game threads");
    return nullptr;
}
extern "C" void host_fiber_delete(HostFiber *f) {
    if (f && f != sCurrent) f->used = 0;
}

// ---------------------------------------------------------------- copies, see host_fiber.h
struct Entry { uint32_t slot, sp, size, saved, started, entry, arg; };

extern "C" size_t host_fibers_size(void) {
    size_t n = 4;
    for (HostFiber &f : sFibers)
        if (f.used) n += sizeof(Entry) + (top_of(&f) - f.sp) + used_of(f);
    return n;
}
extern "C" size_t host_fibers_save(void *out) {
    if (sCurrent) hw_panic("the game cannot be saved from its own thread");
    uint8_t *p = (uint8_t *) out + 4;
    uint32_t count = 0;
    for (HostFiber &f : sFibers) {
        if (!f.used) continue;
        Entry e = {(uint32_t) (&f - sFibers), f.sp, top_of(&f) - f.sp, used_of(f), f.started, (uint32_t) f.entry, (uint32_t) f.arg};
        memcpy(p, &e, sizeof e), p += sizeof e;
        memcpy(p, (void *) f.sp, e.size), p += e.size;
        memcpy(p, f.buf.data, e.saved), p += e.saved;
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
        memcpy(&e, p, sizeof e), p += sizeof e;
        HostFiber &f = sFibers[e.slot];
        f.used = 1, f.sp = e.sp, f.started = e.started;
        f.entry = (void (*)(void *)) e.entry, f.arg = (void *) e.arg;
        memcpy((void *) e.sp, p, e.size), p += e.size;
        memcpy(f.buf.data, p, e.saved), p += e.saved;
        f.buf.at = f.buf.data + e.saved, f.buf.end = f.buf.data + BUFFER_SIZE;
    }
}
// Every stack is a fixed array of the module, so a copy from the same build always fits.
extern "C" int host_fibers_fit(const void *in) {
    uint32_t count;
    memcpy(&count, in, 4);
    const uint8_t *p = (const uint8_t *) in + 4;
    while (count--) {
        Entry e;
        memcpy(&e, p, sizeof e);
        if (e.slot >= MAX_FIBERS || e.sp + e.size != top_of(&sFibers[e.slot]) || e.saved > BUFFER_SIZE) return 0;
        p += sizeof e + e.size + e.saved;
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
        memcpy(&e, p, sizeof e), p += sizeof e;
        HostFiber &f = sFibers[e.slot];
        if (!f.used || f.sp != e.sp || used_of(f) != e.saved || (uint32_t) f.entry != e.entry ||
            (uint32_t) f.arg != e.arg || memcmp(f.buf.data, p + e.size, e.saved)) {
            other = 1;
        } else {
            uint8_t *now = (uint8_t *) e.sp;
            for (uint32_t i = 0; i < e.size; i++) {
                if (now[i] == p[i]) continue;
                ++*leftovers;
                if (change) now[i] = p[i];
            }
        }
        p += e.size + e.saved;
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
        uint32_t *p = (uint32_t *) f.sp;
        const uint32_t *low = (const uint32_t *) sStacks[&f - sFibers];
        for (int i = 0; i < 0x4000 && p > low; i++) {
            seed = seed * 1664525 + 1013904223;
            *--p = seed;
        }
    }
}
#endif
