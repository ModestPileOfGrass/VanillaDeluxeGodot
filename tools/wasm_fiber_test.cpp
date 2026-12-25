// Two game threads that switch from deep inside recursion; then a save, two steps, a load and the same two steps again.
// clang++ --target=wasm32-wasi -O2 -fno-exceptions -nostdlib++ -Icore/hw -Icore/platform core/platform/host_fiber_wasm.cpp tools/wasm_fiber_test.cpp -Wl,--allow-undefined -o fib.wasm && wasm-opt --asyncify -O1 fib.wasm -o fib.opt.wasm
#include <stdio.h>
#include <stdlib.h>
#include "platform.h"
#include "host_fiber.h"
extern "C" void host_run(void (*)(void *), void *);
void hw_panic(const char *m, ...) { puts(m); abort(); }

static HostFiber *a, *b;
static uint32_t total[2];
__attribute__((noinline)) static void deep(int who, int n, uint32_t step) {
    volatile uint32_t local = step * 31 + n + who * 7919;
    if (n) deep(who, n - 1, step);
    else host_fiber_switch(nullptr);
    total[who] = total[who] * 33 + local;  // needs the local after coming back
}
static void thread(void *arg) {
    for (uint32_t step = 1;; step++) deep((int) (size_t) arg, 40, step);
}
static void step(void *) { host_fiber_switch(a), host_fiber_switch(b); }

static uint8_t copy[1 << 20];
int main() {
    a = host_fiber_create(thread, (void *) 0), b = host_fiber_create(thread, (void *) 1);
    for (int i = 0; i < 100; i++) host_run(step, nullptr);
    const uint32_t kept[2] = {total[0], total[1]};
    const size_t size = host_fibers_save(copy);
    host_run(step, nullptr), host_run(step, nullptr);
    const uint32_t first[2] = {total[0], total[1]};
    host_fibers_load(copy);
    total[0] = kept[0], total[1] = kept[1];  // state.cpp restores variables; here by hand
    host_run(step, nullptr), host_run(step, nullptr);
    const bool same = first[0] == total[0] && first[1] == total[1] && first[0] != kept[0];
    printf("copy %zu bytes, replay %s\n", size, same ? "identical" : "DIFFERS");
    return !same;
}
